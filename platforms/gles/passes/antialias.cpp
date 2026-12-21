// Smooths the stairs on edges (FXAA).
#include "engine/data/memstore/memstore.h"
#include "engine/settings.h"
#include "engine/game/game.h"
#include "./draw_state.h"
#include "engine/game/passes/frame.h"

void
deferred_render_ctx::pass_antialias(render_frame_state& frame)
{
  begin_screen(frame);
  texturemaps_aa.set("screen_color", frame.picture);
  // read one picture, write the other
  frame.picture = get_alt_screen_color_map(frame.picture);
  fb_screen->set_colormap_texture(frame.picture, 0, false);

  gl::framebuffer::render_quad(
    shader_fxaa,
    texturemaps_aa,
    math::vec4(0.0f, 0.0f, fb_screen->m_width, fb_screen->m_height));
}
