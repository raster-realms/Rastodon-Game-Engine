// The scene without lights: colour, position, normal, emission and depth of
// every visible point, then the decals over the colours.
#include "engine/data/memstore/memstore.h"
#include "engine/settings.h"
#include "engine/game/game.h"
#include "./draw_state.h"
#include "engine/game/passes/frame.h"

#include "engine/scene/lights/light_culling.h"
#include "engine/scene/visual/effects/effects.h"
#include "engine/scene/visual/effects/gi_probe_grid.h"
#ifdef ENV_MODE_DEBUG
#include "engine/scene/visual/debug/functions.h"
#endif

static void
set_gbuffer_color_masks(rend::context_ifc* ctx,
                        bool albedo,
                        bool pos,
                        bool normal,
                        bool emission,
                        bool albedoAlpha = true)
{
  ctx->set_color_mask_draw_buffer(0, albedo, albedo, albedo, albedoAlpha);
  ctx->set_color_mask_draw_buffer(1, pos, pos, pos, pos);
  ctx->set_color_mask_draw_buffer(2, normal, normal, normal, normal);
  ctx->set_color_mask_draw_buffer(3, emission, emission, emission, emission);
#ifdef ENV_MODE_DEBUG
  ctx->set_color_mask_draw_buffer(4, true, true, true, true);
#endif
}

#ifdef ENV_MODE_DEBUG
static void
clear_gbuffer_debug_mrt(rend::context_ifc* ctx)
{
  reset_gbuffer_color_masks(ctx);
  ctx->set_color_mask_draw_buffer(4, true, true, true, true);
  ctx->clear_color_draw_buffer(4, 0.0f, 0.0f, 0.0f, 0.0f);
  reset_gbuffer_color_masks(ctx);
}

static void
draw_debug_to_gbuffer_mrt(::scene::scene* actscene, const render_features& caps)
{
  if (actscene == NULL || global_settings == NULL) {
    return;
  }

  const bool drawLightDebug =
    global_settings->rendering.draw_light_debug &&
    !global_settings->rendering.skip_scene_render;
  const bool drawMeshDebug = global_settings->rendering.draw_debug_geometry;
  if (!drawLightDebug && !drawMeshDebug) {
    return;
  }

  rend::context_ifc* ctx = rend::context();
  for (int i = 0; i < 4; ++i) {
    ctx->set_color_mask_draw_buffer(i, false, false, false, false);
  }
  ctx->set_color_mask_draw_buffer(4, true, true, true, true);

  ctx->set_depth_test(false);
  ctx->set_depth_mask(false);
  ctx->set_blend(false);

  if (drawLightDebug) {
    ::scene::draw_lights_debug(actscene);
  }
  if (drawMeshDebug) {
    if (caps.gi_probes) {
      for (int gi = 0; gi < actscene->gi_probe_grids.size(); ++gi) {
        ::scene::visual::effects::gi_probe_grid_ctl* grid =
          actscene->gi_probe_grids[gi];
        if (grid == NULL) {
          continue;
        }
        grid->debug_draw();
      }
    }
    ::scene::visual::debug::debug_draw();
  }

  restore_geometry_draw_state(ctx);
}
#endif

void
deferred_render_ctx::apply_camera_cull_mode(::scene::scene* scene)
{
  if (scene == NULL || scene->active_camera == NULL) {
    return;
  }

  rend::context_ifc* ctx = rend::context();
  switch (scene->active_camera->cull_type) {
    case ::scene::camera::CAM_CULL_AUTO:
    case ::scene::camera::CAM_CULL_BACK: {
      ctx->set_cull_mode(rend::cull_mode::CULL_BACK);
    } break;
    case ::scene::camera::CAM_CULL_FRONT: {
      ctx->set_cull_mode(rend::cull_mode::CULL_FRONT);
    } break;
    case ::scene::camera::CAM_CULL_NONE: {
      ctx->set_cull_mode(rend::cull_mode::CULL_NONE);
    } break;
  }
}

void
deferred_render_ctx::render_deferred_decals(::scene::scene* scene,
                                            float dt,
                                            float t)
{
  if (fb_decals == NULL || scene == NULL || m_tex_render_pos == NULL) {
    return;
  }

  rend::context_ifc* ctx = rend::context();
  fb_decals->bind_preserve();
  ctx->set_depth_test(false);
  ctx->set_depth_mask(false);
  ctx->set_blend(true);
  ctx->set_blend_func(rend::blend_factor::BLEND_SRC_ALPHA,
                      rend::blend_factor::BLEND_ONE_MINUS_SRC_ALPHA);
  ctx->set_color_mask(true, true, true, true);

  ::scene::visual::effects::begin_deferred_decal_pass(m_tex_render_pos,
                                                    m_tex_render_normal);
  ::scene::visual::effects::set_effects_draw_filter(
    ::scene::visual::effects::EFFECTS_DRAW_DECALS_ONLY);
  scene->draw(dt, t, gl::shader_program::PROGRAM_RENDERPASS, NULL);
  ::scene::visual::effects::set_effects_draw_filter(
    ::scene::visual::effects::EFFECTS_DRAW_DEFAULT);
  ::scene::visual::effects::end_deferred_decal_pass();

  restore_geometry_draw_state(ctx);
}

void
deferred_render_ctx::render_gbuffer(::scene::scene* scene, float dt, float t)
{
  if (scene == NULL || fb_render == NULL) {
    return;
  }

  int sampleCount = 1;
  if (global_settings != NULL) {
    sampleCount = global_settings->rendering.gbuffer_supersample_count;
  }
  if (sampleCount < 1) {
    sampleCount = 1;
  }
  if (sampleCount > 16) {
    sampleCount = 16;
  }

  fb_render->bind();
  rend::context_ifc* ctx = rend::context();

  ctx->set_depth_test(true);
  ctx->set_depth_mask(true);
  ctx->set_color_mask(true, true, true, true);

  ctx->set_clear_color(0.0f, 0.0f, 0.0f, 0.0f);
  ctx->clear_color_and_depth();
#ifdef ENV_MODE_DEBUG
  clear_gbuffer_debug_mrt(ctx);
#endif

  if (sampleCount <= 1) {
    ctx->set_blend(false);
    scene->clear_subpixel_jitter();
#ifdef ENV_HAS_PROFILING
    profiling::time_start(
      profiling::momentary_values[profiling::DURATION_DRAW_GBUFFER_SCENE]);
#endif
    scene->draw(dt, t, gl::shader_program::PROGRAM_RENDERPASS, NULL);
#ifdef ENV_HAS_PROFILING
    profiling::time_end(
      profiling::momentary_values[profiling::DURATION_DRAW_GBUFFER_SCENE]);
#endif
    render_deferred_decals(scene, dt, t);
    fb_render->bind_preserve();
    ctx->set_blend_func(rend::blend_factor::BLEND_SRC_ALPHA,
                        rend::blend_factor::BLEND_ONE_MINUS_SRC_ALPHA);
    ctx->set_blend_color(1.0f, 1.0f, 1.0f, 1.0f);
#ifdef ENV_MODE_DEBUG
    draw_debug_to_gbuffer_mrt(scene, features());
#endif
    fb_render->unbind();
    return;
  }

  reset_gbuffer_color_masks(ctx);

  static const math::vec2 kGBufferJitter[16] = {
    math::vec2(0.0f, 0.0f),         math::vec2(0.0f, -0.1458f),
    math::vec2(-0.2188f, 0.1458f),  math::vec2(0.2188f, -0.3403f),
    math::vec2(-0.3281f, -0.0486f), math::vec2(0.1094f, 0.2431f),
    math::vec2(-0.1094f, -0.2431f), math::vec2(0.3281f, 0.0486f),
    math::vec2(-0.3828f, 0.3403f),  math::vec2(0.0547f, -0.4051f),
    math::vec2(-0.1641f, -0.1134f), math::vec2(0.2734f, 0.1782f),
    math::vec2(-0.2734f, -0.3079f), math::vec2(0.1641f, -0.0162f),
    math::vec2(-0.0547f, 0.2755f),  math::vec2(0.3828f, -0.2106f),
  };

  ctx->set_blend(false);
  scene->clear_subpixel_jitter();
  set_gbuffer_color_masks(ctx, false, true, true, true);
#ifdef ENV_HAS_PROFILING
  profiling::time_start(
    profiling::momentary_values[profiling::DURATION_DRAW_GBUFFER_SCENE]);
#endif
  scene->draw(dt, t, gl::shader_program::PROGRAM_RENDERPASS, NULL);

  const float weight = 1.0f / (float)sampleCount;
  ctx->clear_color_draw_buffer(0, 0.0f, 0.0f, 0.0f, 1.0f);
  set_gbuffer_color_masks(ctx, true, false, false, false, false);
  ctx->set_blend(true);
  ctx->set_blend_color(weight, weight, weight, 1.0f);
  ctx->set_blend_func(rend::blend_factor::BLEND_CONSTANT_COLOR, rend::blend_factor::BLEND_ONE);
  ctx->set_depth_mask(false);
  ctx->set_depth_func(rend::depth_func::DEPTHFUNC_LEQUAL);

  for (int si = 0; si < sampleCount; ++si) {
    scene->set_subpixel_jitter(kGBufferJitter[si].x, kGBufferJitter[si].y);
    scene->draw(dt, t, gl::shader_program::PROGRAM_RENDERPASS, NULL);
  }
#ifdef ENV_HAS_PROFILING
  profiling::time_end(
    profiling::momentary_values[profiling::DURATION_DRAW_GBUFFER_SCENE]);
#endif

  scene->clear_subpixel_jitter();
  ctx->set_blend(false);
  ctx->set_color_mask_draw_buffer(0, false, false, false, true);
  ctx->clear_color_draw_buffer(0, 0.0f, 0.0f, 0.0f, 1.0f);
  restore_geometry_draw_state(ctx);
  render_deferred_decals(scene, dt, t);
  fb_render->bind_preserve();
#ifdef ENV_MODE_DEBUG
  draw_debug_to_gbuffer_mrt(scene, features());
#endif
  fb_render->unbind();
}

void
deferred_render_ctx::pass_gbuffer(render_frame_state& frame)
{
  apply_camera_cull_mode(frame.scn);
  render_gbuffer(frame.scn, frame.dt, frame.t);

  if (frame.scn->active_camera != NULL) {
    switch (frame.scn->active_camera->cull_type) {
      case ::scene::camera::CAM_CULL_AUTO:
      case ::scene::camera::CAM_CULL_FRONT:
      case ::scene::camera::CAM_CULL_NONE: {
        rend::context()->set_cull_mode(rend::cull_mode::CULL_BACK);
      } break;
    }
  }
}
