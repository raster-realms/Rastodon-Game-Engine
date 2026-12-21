// The glow round bright spots: the lit picture blurred, across then down.
#include "engine/data/memstore/memstore.h"
#include "engine/settings.h"
#include "engine/game/game.h"
#include "./draw_state.h"
#include "engine/game/passes/frame.h"

void
deferred_render_ctx::pass_bloom(render_frame_state& frame)
{
  begin_screen(frame);
  gl::texture* across = get_alt_screen_color_map(frame.picture);
  const _size axis = shader_blur->get_uniform_locat("axis");

  texturemaps_blur.set("tex", frame.picture);
  fb_screen->set_colormap_texture(across, 0, false);

  shader_blur->active_program()->use();
  shader_blur->uniform1i(axis, 0);
  // x-direction
  gl::framebuffer::render_quad(
    shader_blur,
    texturemaps_blur,
    math::vec4(0.0f, 0.0f, fb_screen->m_width, fb_screen->m_height));

  texturemaps_blur.set("tex", across);
  fb_screen->set_colormap_texture(m_tex_screen_blurred, 0, false);

  // y-direction
  shader_blur->active_program()->use();
  shader_blur->uniform1i(axis, 1);
  gl::framebuffer::render_quad(
    shader_blur,
    texturemaps_blur,
    math::vec4(0.0f, 0.0f, fb_screen->m_width, fb_screen->m_height));
}
