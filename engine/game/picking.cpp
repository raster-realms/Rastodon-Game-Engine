#include "./picking.h"

#ifdef ENV_MODE_DEBUG

#include "../data/objects/object.h"
#include "../math/functions.h"
#include "../physics/clock.h"
#include "../scene/lights/light_culling.h"
#include "../scene/scene.h"
#include "../scene/visual/core/drawlist.h"
#include "../scene/visual/debug/functions.h"
#include "../settings.h"
#include "./game.h"
#include "./render_api.h"

#include <engine/rend/rend_api.h>
#include <platforms/gles/common/framebuffer.h>
#include <platforms/gles/common/functions.h>
#include <platforms/gles/common/glstate.h>

static const int cPICK_SEARCH_RADIUS = 18;
static const float cPICK_DEPTH_SLACK = 0.003f;
static const int cPICK_READ_DIM = cPICK_SEARCH_RADIUS * 2 + 1;
static const int cWORLD_POS_READ_RADIUS = 6;
static const int cWORLD_POS_READ_DIM = cWORLD_POS_READ_RADIUS * 2 + 1;

static float s_viewport_min_x = 0.0f;
static float s_viewport_min_y = 0.0f;
static float s_viewport_max_x = 0.0f;
static float s_viewport_max_y = 0.0f;
static bool s_viewport_valid = false;
static bool s_drawn = false;

static _size
decode_pick_buffer_id(const unsigned char* pixel)
{
  const _size encoded =
    ((_size)pixel[0] << 16) | ((_size)pixel[1] << 8) | (_size)pixel[2];
  if (encoded == 0) {
    return cNPOS;
  }
  return encoded - 1;
}

static void
map_screen_px_to_pick_px(const float x,
                         const float y,
                         const int pickW,
                         const int pickH,
                         int& outPx,
                         int& outPy)
{
  outPx = 0;
  outPy = 0;
  if (pickW < 1 || pickH < 1) {
    return;
  }

  if (s_viewport_valid) {
    const float imgW = s_viewport_max_x - s_viewport_min_x;
    const float imgH = s_viewport_max_y - s_viewport_min_y;
    if (imgW >= 1.0f && imgH >= 1.0f) {
      const float relX = x - s_viewport_min_x;
      const float relY = y - s_viewport_min_y;
      outPx = math::fmin(pickW - 1,
                           math::fmax(0, (int)(relX / imgW * (float)pickW)));
      outPy = math::fmin(
        pickH - 1,
        math::fmax(0, (int)((imgH - 1.0f - relY) / imgH * (float)pickH)));
      return;
    }
  }

  if (game_instance == NULL || game_instance->display == NULL) {
    return;
  }
  const float displayW = (float)game_instance->display->width();
  const float displayH = (float)game_instance->display->height();
  if (displayW < 1.0f || displayH < 1.0f) {
    return;
  }
  outPx = math::fmin(
    pickW - 1, math::fmax(0, (int)(x / displayW * (float)pickW)));
  outPy = math::fmin(
    pickH - 1,
    math::fmax(0,
                 (int)((displayH - 1.0f - y) / displayH * (float)pickH)));
}

static bool
in_viewport(const float x, const float y)
{
  if (!s_viewport_valid) {
    return true;
  }
  return x >= s_viewport_min_x && x < s_viewport_max_x &&
         y >= s_viewport_min_y && y < s_viewport_max_y;
}

static bool
render_pick_pass(::scene::scene* scene)
{
  if (game_instance == NULL) {
    return false;
  }
  deferred_render_ctx* graphics =
    as_deferred_render_ctx(game_instance->graphics);
  if (scene == NULL) {
    scene = ::scene::scene::active_scene;
  }
  if (graphics == NULL || scene == NULL || scene->active_camera == NULL) {
    return false;
  }

  gl::framebuffer* renderFb = graphics->fb_render;
  if (renderFb == NULL) {
    return false;
  }

  graphics->ensure_pick_fb_size((uint32)renderFb->getWidth(),
                                (uint32)renderFb->getHeight());

  gl::framebuffer* pickFb = graphics->fb_pick;
  if (pickFb == NULL) {
    return false;
  }

  ::scene::camera* prevCamera = scene->active_camera;

  gl::state_snapshot glState;
  glState.save();

  ::scene::g_gpu_pick_pass_active = true;
  pickFb->bind_id_pass();
  scene->draw(physics::clock::global.dt,
              physics::clock::global.t,
              gl::shader_program::PROGRAM_RENDERPASS,
              NULL);
  ::scene::visual::drawlist::reset_drawing();
  if (global_settings != NULL &&
      global_settings->rendering.draw_debug_geometry) {
    ::scene::draw_lights_debug(scene);
    ::scene::visual::debug::debug_draw();
    ::scene::visual::drawlist::reset_drawing();
  }
  pickFb->unbind();
  ::scene::g_gpu_pick_pass_active = false;

  if (prevCamera != NULL) {
    scene->active_camera = prevCamera;
  }

  glState.restore();
  gl::finish();
  return true;
}

static data::game_object*
pick_object_from_buffers(::scene::scene* scene,
                         const unsigned char* colorBuf,
                         const unsigned int* depthBuf,
                         const int regionW,
                         const int regionH,
                         const int cx,
                         const int cy,
                         const int x0,
                         const int y0,
                         const int x1,
                         const int y1)
{
  _size bestId = cNPOS;
  float bestDepth = 2.0f;
  float bestRing = (float)(cPICK_SEARCH_RADIUS * cPICK_SEARCH_RADIUS + 1);

  const int centerIdx = (cy - y0) * regionW + (cx - x0);
  if (centerIdx >= 0 && centerIdx < regionW * regionH) {
    const _size centerId = decode_pick_buffer_id(colorBuf + centerIdx * 4);
    if (centerId != cNPOS && scene->get_object_by_id(data::g_object_id(
                               centerId, scene)) != NULL) {
      bestId = centerId;
      bestDepth = (float)depthBuf[centerIdx] / 65535.0f;
      bestRing = 0.0f;
    }
  }

  for (int py = y0; py < y1; py++) {
    for (int px = x0; px < x1; px++) {
      const int ox = px - cx;
      const int oy = py - cy;
      const int ring = ox * ox + oy * oy;
      if (ring > cPICK_SEARCH_RADIUS * cPICK_SEARCH_RADIUS) {
        continue;
      }
      const int idx = (py - y0) * regionW + (px - x0);
      const _size pickId = decode_pick_buffer_id(colorBuf + idx * 4);
      if (pickId == cNPOS) {
        continue;
      }
      if (scene->get_object_by_id(data::g_object_id(pickId, scene)) ==
          NULL) {
        continue;
      }
      const float depth = (float)depthBuf[idx] / 65535.0f;
      const float ringF = (float)ring;
      if (depth + cPICK_DEPTH_SLACK < bestDepth) {
        bestDepth = depth;
        bestRing = ringF;
        bestId = pickId;
      } else if (depth <= bestDepth + cPICK_DEPTH_SLACK && ringF < bestRing) {
        bestRing = ringF;
        bestDepth = depth;
        bestId = pickId;
      }
    }
  }

  if (bestId == cNPOS) {
    return NULL;
  }
  return scene->get_object_by_id(data::g_object_id(bestId, scene));
}

void
picking::set_viewport(float x, float y, float w, float h)
{
  s_viewport_min_x = x;
  s_viewport_min_y = y;
  s_viewport_max_x = x + w;
  s_viewport_max_y = y + h;
  s_viewport_valid = w > 1.0f && h > 1.0f;
}

void
picking::clear_viewport()
{
  s_viewport_valid = false;
}

void
picking::update(::scene::scene* scene)
{
  s_drawn = render_pick_pass(scene);
}

data::game_object*
picking::object_at(::scene::scene* scene, float x, float y)
{
  if (!s_drawn || !in_viewport(x, y) ||
      game_instance == NULL) {
    return NULL;
  }
  deferred_render_ctx* graphics =
    as_deferred_render_ctx(game_instance->graphics);
  if (graphics == NULL || graphics->fb_pick == NULL) {
    return NULL;
  }
  if (scene == NULL) {
    scene = ::scene::scene::active_scene;
  }
  if (scene == NULL) {
    return NULL;
  }

  gl::framebuffer* pickFb = graphics->fb_pick;
  const int pickW = (int)pickFb->getWidth();
  const int pickH = (int)pickFb->getHeight();
  if (pickW < 1 || pickH < 1) {
    return NULL;
  }

  int cx = 0;
  int cy = 0;
  map_screen_px_to_pick_px(x, y, pickW, pickH, cx, cy);

  const int x0 = math::fmax(0, cx - cPICK_SEARCH_RADIUS);
  const int y0 = math::fmax(0, cy - cPICK_SEARCH_RADIUS);
  const int x1 = math::fmin(pickW, cx + cPICK_SEARCH_RADIUS + 1);
  const int y1 = math::fmin(pickH, cy + cPICK_SEARCH_RADIUS + 1);
  const int regionW = x1 - x0;
  const int regionH = y1 - y0;
  if (regionW < 1 || regionH < 1) {
    return NULL;
  }

  static unsigned char colorBuf[cPICK_READ_DIM * cPICK_READ_DIM * 4];
  static unsigned int depthBuf[cPICK_READ_DIM * cPICK_READ_DIM];
  pickFb->read_region_rgba_depth(x0, y0, regionW, regionH, colorBuf, depthBuf);

  data::game_object* obj = pick_object_from_buffers(
    scene, colorBuf, depthBuf, regionW, regionH, cx, cy, x0, y0, x1, y1);
  return obj != NULL && obj->is_alive() ? obj : NULL;
}

void
picking::objects_in_rect(::scene::scene* scene,
                         float left,
                         float top,
                         float right,
                         float bottom,
                         structs::list<data::game_object*>& out,
                         int most)
{
  if (!s_drawn || game_instance == NULL) {
    return;
  }
  deferred_render_ctx* graphics =
    as_deferred_render_ctx(game_instance->graphics);
  if (graphics == NULL || graphics->fb_pick == NULL) {
    return;
  }
  if (scene == NULL) {
    scene = ::scene::scene::active_scene;
  }
  if (scene == NULL) {
    return;
  }

  const float l = math::fmin(left, right);
  const float r = math::fmax(left, right);
  const float t = math::fmin(top, bottom);
  const float b = math::fmax(top, bottom);
  if (r - l < 1.0f || b - t < 1.0f) {
    return;
  }

  gl::framebuffer* pickFb = graphics->fb_pick;
  const int pickW = (int)pickFb->getWidth();
  const int pickH = (int)pickFb->getHeight();
  if (pickW < 1 || pickH < 1) {
    return;
  }

  int px0 = 0;
  int py0 = 0;
  int px1 = 0;
  int py1 = 0;
  map_screen_px_to_pick_px(l, t, pickW, pickH, px0, py0);
  map_screen_px_to_pick_px(r, b, pickW, pickH, px1, py1);
  int x0 = math::fmin(px0, px1);
  int y0 = math::fmin(py0, py1);
  int x1 = math::fmax(px0, px1) + 1;
  int y1 = math::fmax(py0, py1) + 1;
  x0 = math::fmax(0, math::fmin(pickW, x0));
  y0 = math::fmax(0, math::fmin(pickH, y0));
  x1 = math::fmax(0, math::fmin(pickW, x1));
  y1 = math::fmax(0, math::fmin(pickH, y1));
  if (x1 <= x0 || y1 <= y0) {
    return;
  }

  static const int cTILE_W = 256;
  static const int cTILE_H = 256;
  static unsigned char tileBuf[cTILE_W * cTILE_H * 4];
  static const int cMAX_SEEN = 4096;
  static _size seenIds[cMAX_SEEN];
  int seenCount = 0;

  for (int ty = y0; ty < y1 && (int)out.size() < most; ty += cTILE_H) {
    const int tileH = math::fmin(cTILE_H, y1 - ty);
    for (int tx = x0; tx < x1 && (int)out.size() < most; tx += cTILE_W) {
      const int tileW = math::fmin(cTILE_W, x1 - tx);
      pickFb->read_region_rgba(tx, ty, tileW, tileH, tileBuf);
      const int pixelCount = tileW * tileH;
      for (int idx = 0; idx < pixelCount && (int)out.size() < most; ++idx) {
        const _size pickId = decode_pick_buffer_id(tileBuf + idx * 4);
        if (pickId == cNPOS) {
          continue;
        }
        bool already = false;
        for (int si = 0; si < seenCount; ++si) {
          if (seenIds[si] == pickId) {
            already = true;
            break;
          }
        }
        if (already) {
          continue;
        }
        data::game_object* obj =
          scene->get_object_by_id(data::g_object_id(pickId, scene));
        if (obj == NULL || !obj->is_alive()) {
          continue;
        }
        if (seenCount < cMAX_SEEN) {
          seenIds[seenCount++] = pickId;
        }
        out.push_back(obj);
      }
    }
  }
}

bool
picking::world_pos_at(float x, float y, math::vec3& pos)
{
  if (!s_drawn || !in_viewport(x, y) ||
      game_instance == NULL) {
    return false;
  }
  deferred_render_ctx* graphics =
    as_deferred_render_ctx(game_instance->graphics);
  if (graphics == NULL || graphics->fb_pick == NULL) {
    return false;
  }

  gl::framebuffer* pickFb = graphics->fb_pick;
  const int pickW = (int)pickFb->getWidth();
  const int pickH = (int)pickFb->getHeight();
  if (pickW < 1 || pickH < 1) {
    return false;
  }

  int cx = 0;
  int cy = 0;
  map_screen_px_to_pick_px(x, y, pickW, pickH, cx, cy);

  const int x0 = math::fmax(0, cx - cWORLD_POS_READ_RADIUS);
  const int y0 = math::fmax(0, cy - cWORLD_POS_READ_RADIUS);
  const int x1 = math::fmin(pickW, cx + cWORLD_POS_READ_RADIUS + 1);
  const int y1 = math::fmin(pickH, cy + cWORLD_POS_READ_RADIUS + 1);
  const int regionW = x1 - x0;
  const int regionH = y1 - y0;
  if (regionW < 1 || regionH < 1) {
    return false;
  }

  static float posBuf[cWORLD_POS_READ_DIM * cWORLD_POS_READ_DIM * 4];
  pickFb->read_region_attachment_rgba_float(
    1, x0, y0, regionW, regionH, posBuf);

  bool found = false;
  int bestRing = cWORLD_POS_READ_RADIUS * cWORLD_POS_READ_RADIUS + 1;
  math::vec3 bestPos(0.0f);
  for (int py = y0; py < y1; py++) {
    for (int px = x0; px < x1; px++) {
      const int idx = (py - y0) * regionW + (px - x0);
      const float* texel = posBuf + idx * 4;
      if (texel[3] < 0.5f) {
        continue;
      }
      const int ox = px - cx;
      const int oy = py - cy;
      const int ring = ox * ox + oy * oy;
      if (ring < bestRing) {
        bestRing = ring;
        bestPos = math::vec3(texel[0], texel[1], texel[2]);
        found = true;
      }
    }
  }

  if (!found) {
    return false;
  }
  pos = bestPos;
  return true;
}

#else

void
picking::set_viewport(float, float, float, float)
{
}

void
picking::clear_viewport()
{
}

void
picking::update(::scene::scene*)
{
}

data::game_object*
picking::object_at(::scene::scene*, float, float)
{
  return NULL;
}

void
picking::objects_in_rect(::scene::scene*, float, float, float, float, structs::list<data::game_object*>&, int)
{
}

bool
picking::world_pos_at(float, float, math::vec3&)
{
  return false;
}

#endif
