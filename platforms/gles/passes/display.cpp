// The finished picture on the window (or nothing, when an editor shows it).
#include "engine/data/memstore/memstore.h"
#include "engine/settings.h"
#include "engine/game/game.h"
#include "./draw_state.h"
#include "engine/game/passes/frame.h"
#include "engine/rend/rend_api.h"

void
deferred_render_ctx::pass_display(render_frame_state& frame)
{
  texturemaps_screen.set("screen_color", frame.picture);
  texturemaps_screen.set("screen_position", m_tex_render_pos);
  restore_default_draw_state(rend::context());
  fb_screen->unbind();

  if (rend::get_backend_hooks().bind_window_target != NULL) {
    rend::get_backend_hooks().bind_window_target();
  }

  const bool skipDisplayBlit = !present_to_display;
  if (skipDisplayBlit) {
    rend::context_ifc* ctx = rend::context();
    ctx->set_viewport({ 0, 0, (int)display->width(), (int)display->height() });
    ctx->set_blend(false);
    ctx->set_depth_test(false);
    ctx->set_color_mask(true, true, true, true);
    ctx->set_clear_color(0.11f, 0.11f, 0.12f, 1.0f);
    ctx->clear_color_buffer();
    restore_default_draw_state(ctx);
    return;
  }

  if (global_settings != NULL) {
    // (an old console's picture, or none: retro_size 0)
    const settings::render_settings& r = global_settings->rendering;
    shader_screen->active_program()->use();
    const int retro = shader_screen->get_uniform_locat("retro");
    if (retro != cNPOS) {
      shader_screen->uniform4f(retro, math::vec4((float)r.retro_size[0], (float)r.retro_size[1], r.retro_fill, 0.0f));
    }
    const int blur = shader_screen->get_uniform_locat("blur");
    if (blur != cNPOS) { // (how far it reaches: a share of the width and of the height)
      const float reach = 0.016f * r.picture_blur;
      shader_screen->uniform4f(blur, math::vec4(reach * (float)display->height() / (float)display->width(), reach, r.picture_dark, 0.0f));
    }
    const int front = shader_screen->get_uniform_locat("front");
    if (front != cNPOS) { // (from where, how near)
      shader_screen->uniform4f(front, math::vec4(frame.cam_pos.x, frame.cam_pos.y, frame.cam_pos.z, r.picture_front));
    }
    const settings::render_settings::picture_tone& t = r.tone;
    const struct
    {
      const char* name;
      math::vec4 v;
    } tones[] = {
      { "tone_levels", math::vec4(t.brightness, t.contrast, t.saturation, t.blacks) },
      { "tone_colour", math::vec4(t.warmth, t.tint, t.vignette, t.levels) },
      { "tone_shadows", math::vec4(t.shadows[0], t.shadows[1], t.shadows[2], 0.0f) },
      { "tone_lights", math::vec4(t.lights[0], t.lights[1], t.lights[2], 0.0f) },
    };
    for (const auto& u : tones) {
      const int at = shader_screen->get_uniform_locat(u.name);
      if (at != cNPOS) {
        shader_screen->uniform4f(at, u.v);
      }
    }
  }
  math::vec4 part(0.0f, 0.0f, display->width(), display->height());
  if (global_settings != NULL) { // (its y from the bottom here)
    const float* p = global_settings->rendering.picture_part;
    part = math::vec4(p[0] * part.z, (1.0f - p[1] - p[3]) * part.w, p[2] * part.z, p[3] * part.w);
  }
  gl::framebuffer::render_quad(shader_screen, texturemaps_screen, part);
}
