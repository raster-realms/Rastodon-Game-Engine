// The shadow maps of every light that needs new ones.
#include "engine/data/memstore/memstore.h"
#include "engine/settings.h"
#include "engine/game/game.h"
#include "./draw_state.h"
#include "engine/game/passes/frame.h"

#include "engine/scene/lights/light.h"
#include "engine/scene/lights/light_culling.h"
#include "engine/scene/lights/lightctl.h"
#include "engine/scene/lights/sun_light.h"

void
deferred_render_ctx::pass_shadows(render_frame_state& frame)
{
  ::scene::scene* actscene = frame.scn;
  const float dt_frame = frame.dt;
  const float t_last = frame.t;
  if (actscene == NULL || actscene->lights.size() <= 0) {
    return;
  }
  actscene->update_scene_collision_trees(0.0f);
  fb_shadow->bind();
  ::scene::apply_shadow_pass_cull_state();
  ::scene::camera* sceneActiveCamera = actscene->active_camera;
  const int prevViewportW = actscene->display != NULL
                              ? actscene->display->width()
                              : (int)fb_shadow->m_width;
  const int prevViewportH = actscene->display != NULL
                              ? actscene->display->height()
                              : (int)fb_shadow->m_height;

#ifdef ENV_HAS_PROFILING
  float shadowBakeAccum = 0.0f;
  float shadowBakeStamp = 0.0f;
#endif

  for (int li = 0; li < actscene->lights.size(); li++) {
    ::scene::light* lightToShadowMap = actscene->lights[li];
    if (lightToShadowMap == NULL || !lightToShadowMap->enabled ||
        !lightToShadowMap->cast_shadows ||
        lightToShadowMap->projector_camera == NULL) {
      continue;
    }

    ::scene::light_ctl* lctl = NULL;
    if (lightToShadowMap->owner != NULL) {
      lctl = lightToShadowMap->owner->light_ctl().ref();
    }
    if (lctl != NULL && !lctl->enabled) {
      continue;
    }

    if (lctl != NULL) {
      if (!lctl->prepare_light_for_shadow_bake()) {
        ::scene::light* lght = lctl->light();
        if (lght != NULL) {
          lght->static_shadow_baked = false;
          lght->omni_shadow_baked = false;
        }
        continue;
      }
      lightToShadowMap = lctl->light();
      if (lightToShadowMap == NULL || lightToShadowMap->shadowmap == NULL) {
        continue;
      }
      lctl->sync_projector_camera_for_bake();
    } else if (lightToShadowMap->shadowmap == NULL) {
      continue;
    }

    // a sun with world bounds: its static shadows baked once (again only if
    // it turns), the cascades drawn live
    math::vec3 sunDirNow = cGLOBAL_VEC_FORWARD;
    if (lightToShadowMap->kind == ::scene::light::LIGHT_TYPE_SUN &&
        lightToShadowMap->owner != NULL) {
      ::scene::light_ctl* sunCtl = lightToShadowMap->owner->light_ctl().ref();
      if (sunCtl != NULL) {
        sunDirNow = sunCtl->world_light_dir();
      }
    }
    const bool sunWorld = lightToShadowMap->kind == ::scene::light::LIGHT_TYPE_SUN &&
                          lightToShadowMap->sun_world_static &&
                          lightToShadowMap->sun_world_size > 0;
    if (sunWorld && lightToShadowMap->sun_world_baked &&
        (sunDirNow - lightToShadowMap->sun_world_baked_dir).length2() > 1e-6f) {
      lightToShadowMap->sun_world_baked = false;
    }

    ::scene::cull_light_casters(actscene, lightToShadowMap);
    ::scene::cull_colliderless_light_casters(actscene, lightToShadowMap);
    if (!sunWorld) {
      ::scene::update_light_caster_invalidation(lightToShadowMap);
    }

    const bool dynamicActive = lightToShadowMap->use_dynamic_shadow &&
                               lightToShadowMap->shadowmap_dynamic != NULL &&
                               (sunWorld || lightToShadowMap->has_dynamic_casters());
    lightToShadowMap->dynamic_shadow_drawn = dynamicActive;

    bool needsStaticBake = false;
    if (sunWorld) {
      needsStaticBake = !lightToShadowMap->sun_world_baked;
    } else if (lightToShadowMap->kind == ::scene::light::LIGHT_TYPE_OMNI) {
      needsStaticBake = lightToShadowMap->static_shadow_dirty ||
                        !lightToShadowMap->omni_shadow_baked;
    } else {
      needsStaticBake = lightToShadowMap->static_shadow_dirty ||
                        !lightToShadowMap->static_shadow_baked;
    }
    if (!needsStaticBake && !dynamicActive) {
      continue;
    }

    if (needsStaticBake) {
      ::scene::refresh_light_caster_armatures(lightToShadowMap,
                                            ::scene::SHADOW_PASS_STATIC);
    }
    if (dynamicActive) {
      ::scene::refresh_light_caster_armatures(lightToShadowMap,
                                            ::scene::SHADOW_PASS_DYNAMIC);
    }

    if (needsStaticBake) {
#ifdef ENV_HAS_PROFILING
      profiling::time_start(shadowBakeStamp);
#endif
      if (sunWorld) {
        ::scene::bake_sun_world_shadow(
          actscene, lightToShadowMap, sunDirNow, fb_shadow, dt_frame, t_last);
        // the casters for the live cascades, again
        ::scene::cull_light_casters(actscene, lightToShadowMap);
        ::scene::cull_colliderless_light_casters(actscene, lightToShadowMap);
      } else if (lightToShadowMap->kind == ::scene::light::LIGHT_TYPE_OMNI) {
        ::scene::bake_omni_static_shadow(
          actscene, lightToShadowMap, fb_shadow, dt_frame, t_last);
      } else if (lightToShadowMap->kind == ::scene::light::LIGHT_TYPE_SUN) {
        math::vec3 sunDir = cGLOBAL_VEC_FORWARD;
        if (lightToShadowMap->owner != NULL) {
          ::scene::light_ctl* sunCtl = lightToShadowMap->owner->light_ctl().ref();
          if (sunCtl != NULL) {
            sunDir = sunCtl->world_light_dir();
          }
        }
        ::scene::bake_sun_cascaded_shadow(
          actscene, lightToShadowMap, sunDir, fb_shadow, dt_frame, t_last);
      } else {
        ::scene::bake_spot_static_shadow(
          actscene, lightToShadowMap, fb_shadow, dt_frame, t_last);
      }
#ifdef ENV_HAS_PROFILING
      profiling::time_end(shadowBakeStamp);
      shadowBakeAccum += shadowBakeStamp;
#endif
      lightToShadowMap->static_shadow_dirty = false;
      lightToShadowMap->m_baked_static_signature =
        lightToShadowMap->m_cached_static_signature;
    }

    if (dynamicActive) {
#ifdef ENV_HAS_PROFILING
      profiling::time_start(shadowBakeStamp);
#endif
      ::scene::bake_dynamic_shadow(
        actscene, lightToShadowMap, fb_shadow, dt_frame, t_last);
#ifdef ENV_HAS_PROFILING
      profiling::time_end(shadowBakeStamp);
      shadowBakeAccum += shadowBakeStamp;
#endif
    }

    ::scene::restore_shadow_framebuffer();
    // what the shadow passes showed of the hidden (culled) objects goes back
    // out of the view
    ::scene::clear_light_shadow_visibility(lightToShadowMap);
  }

  ::scene::restore_shadow_framebuffer();

#ifdef ENV_HAS_PROFILING
  profiling::momentary_values[profiling::DURATION_DRAW_SHADOW_BAKE] =
    shadowBakeAccum;
#endif

  fb_shadow->unbind();
  actscene->active_camera = sceneActiveCamera;
  rend::context()->set_viewport({ 0, 0, prevViewportW, prevViewportH });
  rend::context()->set_cull_face(true);
  ::scene::end_shadow_depth_pass();
}
