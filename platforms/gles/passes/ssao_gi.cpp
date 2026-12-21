// Ambient occlusion (dark corners) and the light of the GI probes, in one go.
#include "engine/data/memstore/memstore.h"
#include "engine/settings.h"
#include "engine/game/game.h"
#include "./draw_state.h"
#include "engine/game/passes/frame.h"

#include "engine/scene/visual/effects/gi_probe_grid.h"

static void
set_ssao_uniforms(gl::shader* shader, void* userdata)
{
  ::scene::visual::effects::gi_probe_grid_ctl* grid =
    (::scene::visual::effects::gi_probe_grid_ctl*)userdata;
  const _size enabledLoc = shader->get_uniform_locat("gi_probe_enabled");
  const _size debugLoc = shader->get_uniform_locat("gi_probe_debug_show");
  const _size energyLoc = shader->get_uniform_locat("gi_energy_multiplier");
  const _size reflMixLoc = shader->get_uniform_locat("gi_reflection_mix");
  const _size cascadeCountLoc =
    shader->get_uniform_locat("gi_cascade_count");
  const _size texDepthLoc = shader->get_uniform_locat("gi_probe_tex_depth");
  const _size zOffsetsLoc =
    shader->get_uniform_locat("gi_cascade_z_offsets");
  const _size aoRadiusLoc = shader->get_uniform_locat("hbao_radius");
  const _size aoBiasLoc = shader->get_uniform_locat("hbao_bias");
  const _size aoIntensityLoc = shader->get_uniform_locat("hbao_intensity");
  const _size aoContrastLoc = shader->get_uniform_locat("hbao_contrast");
  const _size aoGiMixLoc = shader->get_uniform_locat("gi_ssao_mix");
  float aoRadius = global_settings->rendering.ssao_radius;
  float aoGiMix = 0.0f;
  if (grid != NULL && grid->enabled) {
    aoRadius = grid->ao_radius;
    // (instead of what the pipeline file has)
    shader->uniform1f(aoBiasLoc, grid->ao_bias);
    shader->uniform1f(aoIntensityLoc, grid->ao_intensity);
    shader->uniform1f(aoContrastLoc, grid->ao_contrast);
    aoGiMix = grid->ssao_probe_mix;
  }
  if (aoRadiusLoc != cNPOS) {
    shader->uniform1f(aoRadiusLoc, aoRadius);
  }
  if (aoGiMixLoc != cNPOS) {
    shader->uniform1f(aoGiMixLoc, aoGiMix);
  }
  if (debugLoc != cNPOS) {
    shader->uniform1i(
      debugLoc,
      ::scene::visual::effects::gi_probe_grid_ctl::debug_show_only ? 1 : 0);
  }
  if (grid == NULL || !grid->enabled || !grid->is_baked()) {
    gl::texture::unbind(5);
    if (enabledLoc != cNPOS) {
      shader->uniform1i(enabledLoc, 0);
    }
    if (energyLoc != cNPOS) {
      shader->uniform1f(energyLoc, 0.0f);
    }
    if (reflMixLoc != cNPOS) {
      shader->uniform1f(reflMixLoc, 0.0f);
    }
    if (cascadeCountLoc != cNPOS) {
      shader->uniform1i(cascadeCountLoc, 1);
    }
    if (texDepthLoc != cNPOS) {
      shader->uniform1f(texDepthLoc, 0.0f);
    }
    if (zOffsetsLoc != cNPOS) {
      shader->uniform4f(zOffsetsLoc, math::vec4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    return;
  }
  if (energyLoc != cNPOS) {
    shader->uniform1f(energyLoc, grid->energy_multiplier);
  }
  if (reflMixLoc != cNPOS) {
    shader->uniform1f(reflMixLoc, grid->reflection_mix);
  }
  const int rcCount = grid->radiance_cascade_count();
  if (cascadeCountLoc != cNPOS) {
    shader->uniform1i(cascadeCountLoc, rcCount);
  }
  if (texDepthLoc != cNPOS) {
    shader->uniform1f(texDepthLoc, (float)grid->sh_tex_depth());
  }
  if (zOffsetsLoc != cNPOS) {
    float zOff[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    for (int c = 0; c < rcCount && c < 4; ++c) {
      zOff[c] = (float)grid->cascade_z_offset(c);
    }
    shader->uniform4f(zOffsetsLoc,
                      math::vec4(zOff[0], zOff[1], zOff[2], zOff[3]));
  }
  const int probeUnit = 5;
  grid->bind_sh(probeUnit);
  const _size volLoc = shader->get_uniform_locat("gi_probe_sh_volume");
  if (volLoc != cNPOS) {
    shader->texsampler(volLoc, probeUnit);
  }
  if (enabledLoc != cNPOS) {
    shader->uniform1i(enabledLoc, 1);
  }
  math::vec3 wMin = grid->world_bounds_min();
  math::vec3 wMax = grid->world_bounds_max();
  const _size minLoc = shader->get_uniform_locat("gi_probe_bounds_min");
  const _size maxLoc = shader->get_uniform_locat("gi_probe_bounds_max");
  const _size dimsLoc = shader->get_uniform_locat("gi_probe_dims");
  if (minLoc != cNPOS) {
    shader->uniform3f(minLoc, wMin);
  }
  if (maxLoc != cNPOS) {
    shader->uniform3f(maxLoc, wMax);
  }
  if (dimsLoc != cNPOS) {
    shader->uniform3f(dimsLoc,
                      math::vec3((float)grid->dims_x,
                                 (float)grid->dims_y,
                                 (float)grid->dims_z));
  }
}

void
deferred_render_ctx::pass_ssao(render_frame_state& frame)
{
  ::scene::scene* actscene = ::scene::scene::active_scene;
  ::scene::visual::effects::gi_probe_grid_ctl* activeGrid =
    (actscene != NULL) ? actscene->find_active_probe_grid() : NULL;
  const bool runGI =
    global_settings->rendering.do_gi_probes && (activeGrid != NULL) &&
    activeGrid->enabled && activeGrid->is_baked();

  if (!global_settings->rendering.do_SSAO && !runGI) {
    return;
  }
  begin_screen(frame);
  texturemaps_ssao.set("screen_emission", frame.picture);

  frame.picture = get_alt_screen_color_map(frame.picture);
  fb_screen->set_colormap_texture(frame.picture, 0, false);

  ASSERT(shader_ssao != NULL);
#ifdef ENV_MODE_DEBUG
  {
    static int s_lastNumGrids = -1;
    static bool s_lastActiveBaked = false;
    static bool s_lastActiveEnabled = false;
    int numGrids = (actscene != NULL) ? actscene->gi_probe_grids.size() : 0;
    bool activeBaked = (activeGrid != NULL) && activeGrid->is_baked();
    bool activeEnabled = (activeGrid != NULL) && activeGrid->enabled;
    if (numGrids != s_lastNumGrids || activeBaked != s_lastActiveBaked ||
        activeEnabled != s_lastActiveEnabled) {
      char buf[256];
      platf::snprintf(buf,
                       sizeof(buf),
                       "[gi_probe_grid] ssao-pass: registered=%d active=%p "
                       "enabled=%d baked=%d",
                       numGrids,
                       (void*)activeGrid,
                       activeEnabled ? 1 : 0,
                       activeBaked ? 1 : 0);
      platf::log(buf, platf::log_type::NOTICE);
      s_lastNumGrids = numGrids;
      s_lastActiveBaked = activeBaked;
      s_lastActiveEnabled = activeEnabled;
    }
  }
#endif
  gl::framebuffer::render_quad(
    shader_ssao,
    texturemaps_ssao,
    math::vec4(0.0f, 0.0f, fb_screen->m_width, fb_screen->m_height),
    &frame.uniforms,
    set_ssao_uniforms,
    activeGrid);
}
