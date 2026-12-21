// Everything into one picture: lights, bloom, sky (and the clouds a pass of the
// game gives, see set_sky_clouds), water, then
// exposure and gamma.
#include "engine/data/memstore/memstore.h"
#include "engine/settings.h"
#include "engine/game/game.h"
#include "./draw_state.h"
#include "engine/game/passes/frame.h"

void
deferred_render_ctx::pass_compose(render_frame_state& frame)
{
  begin_screen(frame);
  const _size bloomLoc = shader_compose->get_uniform_locat("bloom");
  const _size bloomIntensityLoc = shader_compose->get_uniform_locat("bloom_intensity");
  const _size exposureLoc = shader_compose->get_uniform_locat("exposure");
  const _size gammaLoc = shader_compose->get_uniform_locat("gamma");

  texturemaps_compose.set("screen_emission", frame.picture);
  frame.picture = get_alt_screen_color_map(frame.picture);
  fb_screen->set_colormap_texture(frame.picture, 0, false);

  gl::texture* skyTex = global_settings != NULL
                          ? static_cast<gl::texture*>(global_settings->rendering.sky_texture)
                          : NULL;
  texturemaps_compose.set("sky_equirect", skyTex != NULL ? skyTex : m_tex_render_albedo);

  // (from a pass of the game, for this frame)
  gl::texture* cloudMap = m_sky_clouds;
  gl::texture* cloudView = m_sky_clouds_view;
  m_sky_clouds = m_sky_clouds_view = NULL;
  texturemaps_compose.set("sky_cloud_map", cloudMap != NULL ? cloudMap : m_tex_render_albedo);
  texturemaps_compose.set("sky_cloud_view", cloudView != NULL ? cloudView : m_tex_render_albedo);

  // Set uniforms
  shader_compose->active_program()->use();
  shader_compose->uniform1i(bloomLoc,
                            global_settings->rendering.do_bloom && m_pipeline.has_pass("bloom"));
  if (bloomIntensityLoc != cNPOS) {
    shader_compose->uniform1f(bloomIntensityLoc, frame.look.bloom_intensity);
  }
  if (exposureLoc != cNPOS) {
    shader_compose->uniform1f(exposureLoc, frame.look.exposure);
  }
  if (gammaLoc != cNPOS) {
    shader_compose->uniform1f(gammaLoc, frame.look.gamma);
  }
  // the sky rebuilds its view rays from it
  {
    shader_compose->uniform16f(shader_compose->get_uniform_locat("invViewProj"),
                               frame.view_proj_inverse,
                               false);
    shader_compose->uniform1i(shader_compose->get_uniform_locat("sky_enabled"),
                              skyTex != NULL ? 1 : 0);
    // the procedural sky, and what the water's reflections need: the view's
    // projection and the camera
    if (global_settings != NULL) {
      const auto& r = global_settings->rendering;
      shader_compose->uniform1i(shader_compose->get_uniform_locat("sky_procedural"), r.sky_procedural ? 1 : 0);
      shader_compose->uniform3f(shader_compose->get_uniform_locat("sky_zenith"),
                                math::vec3(r.sky_zenith[0], r.sky_zenith[1], r.sky_zenith[2]));
      shader_compose->uniform3f(shader_compose->get_uniform_locat("sky_horizon"),
                                math::vec3(r.sky_horizon[0], r.sky_horizon[1], r.sky_horizon[2]));
      shader_compose->uniform3f(shader_compose->get_uniform_locat("sky_sun"),
                                math::vec3(r.sky_sun[0], r.sky_sun[1], r.sky_sun[2]));
      shader_compose->uniform3f(shader_compose->get_uniform_locat("sky_sun_dir"),
                                math::vec3(r.sky_sun_dir[0], r.sky_sun_dir[1], r.sky_sun_dir[2]));
      shader_compose->uniform1i(shader_compose->get_uniform_locat("sky_cloud_mode"),
                                cloudMap == NULL ? 0 : (cloudView != NULL ? 2 : 1));
      shader_compose->uniform1i(shader_compose->get_uniform_locat("water_plane"), r.water_plane ? 1 : 0);
      shader_compose->uniform4f(shader_compose->get_uniform_locat("water_info"),
                                math::vec4(r.water_level, r.water_clarity, 0.0f, 0.0f));
      shader_compose->uniform3f(shader_compose->get_uniform_locat("water_colour"),
                                math::vec3(r.water_colour[0], r.water_colour[1], r.water_colour[2]));
    }
    shader_compose->uniform16f(shader_compose->get_uniform_locat("viewProj"), frame.proj * frame.view, false);
    shader_compose->uniform3f(shader_compose->get_uniform_locat("camPos"), frame.cam_pos);
  }

  // Compose frame and adjust colors
  gl::framebuffer::render_quad(
    shader_compose,
    texturemaps_compose,
    math::vec4(0.0f, 0.0f, fb_screen->m_width, fb_screen->m_height));
}
