// Every light over the whole picture, one after the other, each adding to the
// one before.
#include "engine/data/memstore/memstore.h"
#include "engine/settings.h"
#include "engine/game/game.h"
#include "./draw_state.h"
#include "engine/game/passes/frame.h"

#include "engine/scene/lights/light.h"
#include "engine/scene/lights/lightctl.h"

void
deferred_render_ctx::pass_lights(render_frame_state& frame)
{
  begin_screen(frame);

  static int uniform_loc[32] = {};
  static int shadow_uniform_loc[32] = {};
  static const gl::shader* of = NULL; // (another pipeline can have another one)
  if (of != shader_lights) {
    uniform_loc[0] = shader_lights->get_uniform_locat("num_lights");
    uniform_loc[1] = shader_lights->get_uniform_locat("light_pos");
    uniform_loc[2] = shader_lights->get_uniform_locat("light_col_pow");
    uniform_loc[3] = shader_lights->get_uniform_locat("light_projection_view");
    uniform_loc[6] = shader_lights->get_uniform_locat("light_dir");
    uniform_loc[7] = shader_lights->get_uniform_locat("light_type");
    uniform_loc[8] = shader_lights->get_uniform_locat("light_range");
    uniform_loc[9] = shader_lights->get_uniform_locat("spot_cos_angle");
    uniform_loc[10] = shader_lights->get_uniform_locat("use_projection_mask");
    uniform_loc[11] = shader_lights->get_uniform_locat("use_dynamic_shadow");
    uniform_loc[12] = shader_lights->get_uniform_locat("omni_shadow_baked");
    uniform_loc[14] = shader_lights->get_uniform_locat("static_shadow_baked");
    uniform_loc[18] = shader_lights->get_uniform_locat("cast_shadows");
    uniform_loc[19] = shader_lights->get_uniform_locat("use_blurred_shadow");
    uniform_loc[13] = shader_lights->get_uniform_locat("light_omni_projview");
    uniform_loc[15] =
      shader_lights->get_uniform_locat("light_sun_cascade_projview");
    uniform_loc[16] =
      shader_lights->get_uniform_locat("light_sun_cascade_splits");
    uniform_loc[17] = shader_lights->get_uniform_locat("sun_cascade_count");
    uniform_loc[27] = shader_lights->get_uniform_locat("sun_world_static");
    uniform_loc[28] =
      shader_lights->get_uniform_locat("light_sun_world_projview");
    uniform_loc[20] = shader_shadow_blur->get_uniform_locat("axis");
    uniform_loc[23] = shader_lights->get_uniform_locat("lambert_scale");
    uniform_loc[24] = shader_lights->get_uniform_locat("ambient_light");
    shadow_uniform_loc[1] = shader_shadow_mask->get_uniform_locat("light_pos");
    shadow_uniform_loc[2] =
      shader_shadow_mask->get_uniform_locat("light_col_pow");
    shadow_uniform_loc[3] =
      shader_shadow_mask->get_uniform_locat("light_projection_view");
    shadow_uniform_loc[6] = shader_shadow_mask->get_uniform_locat("light_dir");
    shadow_uniform_loc[7] = shader_shadow_mask->get_uniform_locat("light_type");
    shadow_uniform_loc[8] =
      shader_shadow_mask->get_uniform_locat("light_range");
    shadow_uniform_loc[9] =
      shader_shadow_mask->get_uniform_locat("spot_cos_angle");
    shadow_uniform_loc[11] =
      shader_shadow_mask->get_uniform_locat("use_dynamic_shadow");
    shadow_uniform_loc[12] =
      shader_shadow_mask->get_uniform_locat("omni_shadow_baked");
    shadow_uniform_loc[14] =
      shader_shadow_mask->get_uniform_locat("static_shadow_baked");
    shadow_uniform_loc[18] =
      shader_shadow_mask->get_uniform_locat("cast_shadows");
    shadow_uniform_loc[13] =
      shader_shadow_mask->get_uniform_locat("light_omni_projview");
    shadow_uniform_loc[15] =
      shader_shadow_mask->get_uniform_locat("light_sun_cascade_projview");
    shadow_uniform_loc[16] =
      shader_shadow_mask->get_uniform_locat("light_sun_cascade_splits");
    shadow_uniform_loc[17] =
      shader_shadow_mask->get_uniform_locat("sun_cascade_count");
    shadow_uniform_loc[19] =
      shader_shadow_mask->get_uniform_locat("sun_world_static");
    shadow_uniform_loc[20] =
      shader_shadow_mask->get_uniform_locat("light_sun_world_projview");
    of = shader_lights;
  }

  // Render light volumes in screenspace
  ::scene::scene* actscene = ::scene::scene::active_scene;
  const int numLights = actscene->lights.size();

  gl::texture* lastEmissionColorMap = frame.picture;

  if (numLights > 0) {
    texturemaps_lights.set("screen_emission", m_tex_render_emission);

    shader_lights->active_program()->use();
    shader_lights->uniform1i(uniform_loc[0], numLights);
    if (uniform_loc[23] != cNPOS) {
      shader_lights->uniform1f(uniform_loc[23], frame.look.lambert_scale);
    }
    if (uniform_loc[24] != cNPOS) {
      shader_lights->uniform1f(uniform_loc[24], frame.look.ambient_light);
    }

    for (int li = 0; li < numLights; li++) {
      ::scene::light* lightObj = actscene->lights[li];
      if (!lightObj->enabled) {
        continue;
      }

      ::scene::camera* lightCam = NULL;
      math::vec3 lightDir = cGLOBAL_VEC_FORWARD;
      if (lightObj->owner != NULL) {
        ::scene::light_ctl* lctl = lightObj->owner->light_ctl().ref();
        if (lctl != NULL) {
          if (!lctl->enabled) {
            continue;
          }
          lctl->sync_light_for_render();
          lightObj = lctl->light();
          if (lightObj == NULL) {
            continue;
          }
          lightCam = lctl->projector_camera();
          if (lightObj->kind == ::scene::light::LIGHT_TYPE_SUN) {
            lightDir = lctl->world_light_dir();
          } else {
            lightDir = lightCam->dir();
          }
        }
      } else {
        lightCam = lightObj->projector_camera;
      }

      if (lightCam == NULL) {
        continue;
      }

      if (lightObj->owner == NULL) {
        lightCam->recompute_view_mat4();
        lightCam->recompute_projection_mat4(lightCam->aspect);
        lightDir = lightCam->dir();
      }

      if (lightObj->light_color_power.w <= 0.0f) {
        continue;
      }

      gl::texture* shadowTex = NULL;
      if (lightObj->owner != NULL) {
        ::scene::light_ctl* shadowLctl = lightObj->owner->light_ctl().ref();
        if (shadowLctl != NULL) {
          shadowTex = shadowLctl->shadowmap_tex();
        }
      }
      if (shadowTex == NULL) {
        shadowTex = lightObj->shadowmap;
      }
      // a sun's baked world map stands in for its static cascades
      const bool sunWorldReady = lightObj->kind == ::scene::light::LIGHT_TYPE_SUN &&
                                 lightObj->sun_world_static &&
                                 lightObj->sun_world_baked &&
                                 lightObj->sun_world_map != NULL;
      if (sunWorldReady) {
        shadowTex = lightObj->sun_world_map;
      }
      if (uniform_loc[27] != cNPOS) {
        shader_lights->uniform1i(uniform_loc[27], sunWorldReady ? 1 : 0);
      }
      if (sunWorldReady && uniform_loc[28] != cNPOS) {
        shader_lights->uniform16f(uniform_loc[28], lightObj->sun_world_projview, false);
      }
      gl::texture* defaultShadowTex =
        data::memstore::get_resource_ref("__default_shadow_depthmap")
          .as_texture();
      texturemaps_lights.set("light_shadowmap",
                             shadowTex != NULL ? shadowTex : defaultShadowTex);
      texturemaps_lights.set("light_shadowmap_dynamic",
                             lightObj->shadowmap_dynamic != NULL
                               ? lightObj->shadowmap_dynamic
                               : defaultShadowTex);
      if (uniform_loc[11] != cNPOS) {
        shader_lights->uniform1i(
          uniform_loc[11],
          (lightObj->shadowmap_dynamic != NULL && lightObj->dynamic_shadow_drawn)
            ? 1
            : 0);
      }
      const bool omniShadowReady =
        shadowTex != NULL && lightObj->omni_shadow_baked;
      const bool staticShadowReady = shadowTex != NULL &&
                                     lightObj->static_shadow_baked &&
                                     lightObj->cast_shadows;
      shader_lights->uniform1i(uniform_loc[12], omniShadowReady ? 1 : 0);
      shader_lights->uniform1i(uniform_loc[14], staticShadowReady ? 1 : 0);
      if (uniform_loc[18] != cNPOS) {
        shader_lights->uniform1i(uniform_loc[18],
                                 lightObj->cast_shadows ? 1 : 0);
      }
      if (lightObj->projection_mask != NULL) {
        texturemaps_lights.set("light_projection_mask",
                               lightObj->projection_mask);
        shader_lights->uniform1i(uniform_loc[10], 1);
      } else {
        shader_lights->uniform1i(uniform_loc[10], 0);
      }

      shader_lights->uniform3f(uniform_loc[1], lightCam->pos());
      shader_lights->uniform3f(uniform_loc[6], lightDir);
      shader_lights->uniform1i(uniform_loc[7], (int)lightObj->kind);
      shader_lights->uniform1f(uniform_loc[8], lightObj->range);
      const float halfSpotRad =
        lightObj->spot_angle_deg * (cPI / 180.0f) * 0.5f;
      shader_lights->uniform1f(uniform_loc[9], cosf(halfSpotRad));

      shader_lights->uniform4f(uniform_loc[2], lightObj->light_color_power);

      math::mat4 lightProjView = lightCam->get_projection_view_mat4();
      if (staticShadowReady &&
          lightObj->kind == ::scene::light::LIGHT_TYPE_PROJ_CONE) {
        lightProjView = lightObj->static_shadow_projview;
      } else if (staticShadowReady &&
                 lightObj->kind == ::scene::light::LIGHT_TYPE_PROJ) {
        lightProjView = lightObj->static_shadow_projview;
      }
      shader_lights->uniform16f(uniform_loc[3], lightProjView, false);

      if (lightObj->kind == ::scene::light::LIGHT_TYPE_OMNI &&
          uniform_loc[13] != cNPOS) {
        gl::shader::uniform16fxN(uniform_loc[13],
                                 lightObj->omni_face_projview,
                                 ::scene::light::OMNI_FACE_COUNT,
                                 false);
      }

      if (lightObj->kind == ::scene::light::LIGHT_TYPE_SUN) {
        if (uniform_loc[15] != cNPOS) {
          gl::shader::uniform16fxN(uniform_loc[15],
                                   lightObj->sun_cascade_projview,
                                   ::scene::light::SUN_CASCADE_COUNT,
                                   false);
        }
        if (uniform_loc[16] != cNPOS) {
          shader_lights->uniform4f(uniform_loc[16],
                                   lightObj->sun_cascade_splits[0],
                                   lightObj->sun_cascade_splits[1],
                                   lightObj->sun_cascade_splits[2],
                                   lightObj->sun_cascade_splits[3]);
        }
        if (uniform_loc[17] != cNPOS) {
          shader_lights->uniform1i(uniform_loc[17],
                                   ::scene::light::SUN_CASCADE_COUNT);
        }
      }

      const bool useShadow =
        (lightObj->kind == ::scene::light::LIGHT_TYPE_OMNI)
          ? omniShadowReady
          : staticShadowReady;

      int useBlurredShadow = 0;

      const bool useShadowBlur = useShadow && lightObj->cast_shadows &&
                                 global_settings->rendering.do_shadow_blur &&
                                 fb_shadow_mask != NULL;

      if (useShadowBlur && shadowTex != NULL) {
        texturemaps_shadow_mask.set("light_shadowmap", shadowTex);
        int maskUseDynamicShadow = 0;
        if (lightObj->shadowmap_dynamic != NULL &&
            lightObj->dynamic_shadow_drawn) {
          texturemaps_shadow_mask.set("light_shadowmap_dynamic",
                                      lightObj->shadowmap_dynamic);
          maskUseDynamicShadow = 1;
        }

        shader_shadow_mask->active_program()->use();
        if (shadow_uniform_loc[19] != cNPOS) {
          shader_shadow_mask->uniform1i(shadow_uniform_loc[19], sunWorldReady ? 1 : 0);
        }
        if (sunWorldReady && shadow_uniform_loc[20] != cNPOS) {
          shader_shadow_mask->uniform16f(shadow_uniform_loc[20], lightObj->sun_world_projview, false);
        }
        shader_shadow_mask->uniform3f(shadow_uniform_loc[1], lightCam->pos());
        shader_shadow_mask->uniform3f(shadow_uniform_loc[6], lightDir);
        shader_shadow_mask->uniform1i(shadow_uniform_loc[7],
                                      (int)lightObj->kind);
        shader_shadow_mask->uniform1f(shadow_uniform_loc[8], lightObj->range);
        shader_shadow_mask->uniform1f(shadow_uniform_loc[9], cosf(halfSpotRad));
        shader_shadow_mask->uniform1i(shadow_uniform_loc[12],
                                      omniShadowReady ? 1 : 0);
        if (shadow_uniform_loc[11] != cNPOS) {
          shader_shadow_mask->uniform1i(shadow_uniform_loc[11],
                                        maskUseDynamicShadow);
        }
        shader_shadow_mask->uniform1i(shadow_uniform_loc[14],
                                      staticShadowReady ? 1 : 0);
        if (shadow_uniform_loc[18] != cNPOS) {
          shader_shadow_mask->uniform1i(shadow_uniform_loc[18],
                                        lightObj->cast_shadows ? 1 : 0);
        }
        shader_shadow_mask->uniform4f(shadow_uniform_loc[2],
                                      lightObj->light_color_power);
        shader_shadow_mask->uniform16f(
          shadow_uniform_loc[3], lightProjView, false);

        if (lightObj->kind == ::scene::light::LIGHT_TYPE_OMNI &&
            shadow_uniform_loc[13] != cNPOS) {
          gl::shader::uniform16fxN(shadow_uniform_loc[13],
                                   lightObj->omni_face_projview,
                                   ::scene::light::OMNI_FACE_COUNT,
                                   false);
        }

        if (lightObj->kind == ::scene::light::LIGHT_TYPE_SUN) {
          if (shadow_uniform_loc[15] != cNPOS) {
            gl::shader::uniform16fxN(shadow_uniform_loc[15],
                                     lightObj->sun_cascade_projview,
                                     ::scene::light::SUN_CASCADE_COUNT,
                                     false);
          }
          if (shadow_uniform_loc[16] != cNPOS) {
            shader_shadow_mask->uniform4f(shadow_uniform_loc[16],
                                          lightObj->sun_cascade_splits[0],
                                          lightObj->sun_cascade_splits[1],
                                          lightObj->sun_cascade_splits[2],
                                          lightObj->sun_cascade_splits[3]);
          }
          if (shadow_uniform_loc[17] != cNPOS) {
            shader_shadow_mask->uniform1i(shadow_uniform_loc[17],
                                          ::scene::light::SUN_CASCADE_COUNT);
          }
        }

        const math::vec4 screenRect(0.0f,
                                    0.0f,
                                    (float)fb_shadow_mask->m_width,
                                    (float)fb_shadow_mask->m_height);

        fb_shadow_mask->bind();
        fb_shadow_mask->set_colormap_texture(m_tex_shadow_mask, 0, false);
        rend::context()->clear_color_draw_buffer(0, 0.0f, 0.0f, 0.0f, 1.0f);
        gl::framebuffer::render_quad(shader_shadow_mask,
                                     texturemaps_shadow_mask,
                                     screenRect,
                                     &frame.uniforms);

        fb_shadow_mask->set_colormap_texture(m_tex_shadow_mask_blur, 0, false);
        texturemaps_shadow_blur.set("tex", m_tex_shadow_mask);
        texturemaps_shadow_blur.set("tex_edge", m_tex_shadow_mask);
        shader_shadow_blur->active_program()->use();
        shader_shadow_blur->uniform1i(uniform_loc[20], 0);
        gl::framebuffer::render_quad(shader_shadow_blur,
                                     texturemaps_shadow_blur,
                                     screenRect,
                                     &frame.uniforms);

        fb_shadow_mask->set_colormap_texture(m_tex_shadow_mask, 0, false);
        texturemaps_shadow_blur.set("tex", m_tex_shadow_mask_blur);
        texturemaps_shadow_blur.set("tex_edge", m_tex_shadow_mask);
        shader_shadow_blur->uniform1i(uniform_loc[20], 1);
        gl::framebuffer::render_quad(shader_shadow_blur,
                                     texturemaps_shadow_blur,
                                     screenRect,
                                     &frame.uniforms);

        texturemaps_lights.set("light_shadow_mask", m_tex_shadow_mask);
        useBlurredShadow = 1;
        fb_shadow_mask->unbind();
        fb_screen->bind_preserve();
        shader_lights->active_program()->use();
      }

      if (uniform_loc[19] != cNPOS) {
        shader_lights->uniform1i(uniform_loc[19], useBlurredShadow);
      }

      texturemaps_lights.set("screen_emission", lastEmissionColorMap);
      lastEmissionColorMap = get_alt_screen_color_map(lastEmissionColorMap);
      fb_screen->set_colormap_texture(lastEmissionColorMap, 0, false);

      gl::framebuffer::render_quad(
        shader_lights,
        texturemaps_lights,
        math::vec4(0.0f, 0.0f, fb_screen->m_width, fb_screen->m_height),
        &frame.uniforms);
    }
  }

  frame.picture = lastEmissionColorMap;
}
