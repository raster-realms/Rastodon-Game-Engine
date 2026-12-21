#include "./text_label.h"

#include <engine/rend/helpers.h>

#include "../../../gl.h"
#include "../../../data/memstore/memstore.h"
#include "../../../data/objects/object.h"
#include "../../../game/game.h"
#include "../../../geom/transform.h"
#include "../../scene.h"
#include "../effects/billboard_pool.h"
#include "../effects/effects.h"
#include "../effects/effects_util.h"

#include <platforms/gles/common/texturefont.h>
#include <engine/3rdparty/stb/stb_truetype.h>

#include <string.h>

namespace scene {
namespace visual {

text_label::text_label()
  : mesh_instance()
  , enabled(true)
  , fixed_screen_size(false)
  , type(billboard::BILLBOARDTYPE_FACING)
  , size(1.0f)
  , color(1.0f, 1.0f, 1.0f, 1.0f)
  , m_font_tex(NULL)
  , m_glyph_count(0)
{
  m_drawable = NULL;
  memset(m_glyphs, 0, sizeof(m_glyphs));
  for (int i = 0; i < MAX_GLYPHS; ++i) {
    m_glyphs[i].pool_slot = -1;
  }
}

text_label::text_label(const text_label& orig)
  : mesh_instance(orig)
  , enabled(orig.enabled)
  , fixed_screen_size(orig.fixed_screen_size)
  , type(orig.type)
  , size(orig.size)
  , color(orig.color)
  , text(orig.text)
  , m_font_tex(NULL)
  , m_glyph_count(0)
{
  m_drawable = NULL;
  memset(m_glyphs, 0, sizeof(m_glyphs));
  for (int i = 0; i < MAX_GLYPHS; ++i) {
    m_glyphs[i].pool_slot = -1;
  }
}

text_label::~text_label()
{
  uninit();
}

void
text_label::set_text(const char* value)
{
  text = value != NULL ? value : "";
  rebuild_layout();
}

void
text_label::set_size(float newSize)
{
  size = math::fmax(newSize, 0.001f);
  sync_to_pool();
}

void
text_label::set_color(const math::vec4& newColor)
{
  color = newColor;
  sync_to_pool();
}

void
text_label::set_mode(billboard::billboard_type newMode)
{
  type = newMode;
  sync_to_pool();
}

gl::texture*
text_label::albedo() const
{
  return m_font_tex;
}

math::vec3
text_label::world_pos() const
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return cVEC_ZERO;
  }
  return ctx->transform()->world().pos();
}

int
text_label::font_shader_mode() const
{
  return billboard::shader_mode_for(type) + 2;
}

float
text_label::layout_scale() const
{
  float worldSize = size;
  if (fixed_screen_size) {
    ::scene::scene* scene = NULL;
    if (ctx != NULL && ctx->scene_node().ref() != NULL) {
      scene = ctx->scene_node()->get_active_scene();
    }
    if (scene == NULL) {
      scene = ::scene::scene::active_scene;
    }
    if (scene != NULL && scene->active_camera != NULL) {
      ::scene::camera* cam = scene->active_camera;
      cam->recompute_basis_vectors();

      float screenH = 0.0f;
      int viewport[4] = {0, 0, 0, 0};
      rend::context()->get_viewport(viewport);
      screenH = (float)viewport[3];
      if (screenH <= 0.0f && game_instance != NULL &&
          game_instance->graphics != NULL) {
        screenH = (float)game_instance->graphics->screen_height();
      }
      if (screenH > 0.0f) {
        const float pixelSize = size;
        if (cam->projection_type == ::scene::camera::CAM_PROJ_ORTHO) {
          worldSize = 2.0f * cam->ortho_half_h * (pixelSize / screenH);
        } else {
          const math::vec3 pos = world_pos();
          const math::vec3 delta = pos - cam->pos();
          const float dist =
            math::fmax(math::fabsf(delta.dot(cam->dir())), cam->znear);
          const float fovRad = cam->fov * cDEG2RAD;
          worldSize = 2.0f * dist * math::fast_tan(fovRad * 0.5f) *
                      (pixelSize / screenH);
        }
      }
    }
  } else if (ctx != NULL && ctx->transform().ref() != NULL) {
    const math::mat3& scl = ctx->transform()->world().scale();
    const float scaleFactor =
      math::fmax(math::fmax(scl.e00, scl.e11), scl.e22);
    worldSize *= math::fmax(scaleFactor, 1.0f);
  }

  gl::texture_font* font = NULL;
  if (game_instance != NULL && game_instance->assets != NULL) {
    data::stored_resource<gl::texture_font>** mainFont =
      game_instance->assets->texture_fonts["__default_font"];
    if (mainFont != NULL && *mainFont != NULL) {
      font = (*mainFont)->get();
    }
  }
  const float bakedH =
    font != NULL ? font->getBakedHeight() : 32.0f;
  return worldSize / math::fmax(bakedH, 1.0f);
}

void
text_label::release_glyphs()
{
  ::scene::visual::effects::billboard_pool& pool =
    ::scene::visual::effects::billboard_pool::get();
  for (int i = 0; i < m_glyph_count; ++i) {
    if (m_glyphs[i].pool_slot >= 0) {
      pool.release(m_glyphs[i].pool_slot);
      m_glyphs[i].pool_slot = -1;
    }
  }
  m_glyph_count = 0;
}

void
text_label::rebuild_layout()
{
  release_glyphs();
  m_font_tex = NULL;

  if (text.getLength() == 0 || !enabled) {
    return;
  }

  gl::texture_font* font = NULL;
  if (game_instance != NULL && game_instance->assets != NULL) {
    data::stored_resource<gl::texture_font>** mainFont =
      game_instance->assets->texture_fonts["__default_font"];
    if (mainFont != NULL && *mainFont != NULL) {
      font = (*mainFont)->get();
    }
  }
  if (font == NULL) {
    return;
  }

  m_font_tex = font;
  const int atlasW = font->getWidth();
  const int atlasH = font->getHeight();
  const float lineH = font->getBakedHeight();
  if (atlasW <= 0 || atlasH <= 0 || lineH <= 0.0f) {
    return;
  }

  float penX = 0.0f;
  float penY = 0.0f;
  float minX = 0.0f;
  float minY = 0.0f;
  float maxX = 0.0f;
  float maxY = 0.0f;
  bool hasGlyph = false;

  struct pending_glyph
  {
    stbtt_aligned_quad quad;
  };
  pending_glyph pending[MAX_GLYPHS];
  int pendingCount = 0;

  for (const char* p = text.cstr(); *p != '\0'; ++p) {
    if (*p >= 32 && *p < 128) {
      stbtt_aligned_quad q;
      stbtt_GetBakedQuad(font->getCData(),
                         atlasW,
                         atlasH,
                         *p - 32,
                         &penX,
                         &penY,
                         &q,
                         1);
      if (q.x1 - q.x0 < 1e-4f || q.y1 - q.y0 < 1e-4f) {
        continue;
      }
      if (!hasGlyph) {
        minX = q.x0;
        minY = q.y0;
        maxX = q.x1;
        maxY = q.y1;
        hasGlyph = true;
      } else {
        minX = math::fmin(minX, q.x0);
        minY = math::fmin(minY, q.y0);
        maxX = math::fmax(maxX, q.x1);
        maxY = math::fmax(maxY, q.y1);
      }
      if (pendingCount < MAX_GLYPHS) {
        pending[pendingCount++].quad = q;
      }
    } else if (*p == '\n') {
      penX = 0.0f;
      penY += lineH;
    }
  }

  if (!hasGlyph || pendingCount <= 0) {
    return;
  }

  const float centerX = (minX + maxX) * 0.5f;
  const float centerY = (minY + maxY) * 0.5f;

  ::scene::visual::effects::init_effects_visuals();
  ::scene::visual::effects::billboard_pool& pool =
    ::scene::visual::effects::billboard_pool::get();

  for (int i = 0; i < pendingCount; ++i) {
    const stbtt_aligned_quad& q = pending[i].quad;
    const int slot = pool.acquire(this);
    if (slot < 0) {
      break;
    }

    glyph_info& g = m_glyphs[m_glyph_count++];
    g.pool_slot = slot;
    g.local_x = (q.x0 + q.x1) * 0.5f - centerX;
    g.local_y = (q.y0 + q.y1) * 0.5f - centerY;
    g.width = q.x1 - q.x0;
    g.height = q.y1 - q.y0;
    g.uv = math::vec4(q.s0, q.t0, q.s1, q.t1);
  }

  sync_to_pool();
}

void
text_label::sync_to_pool()
{
  if (m_glyph_count <= 0 || m_font_tex == NULL) {
    return;
  }

  const math::vec3 anchor = world_pos();
  const float scale = layout_scale();
  const int mode = font_shader_mode();
  const bool active = enabled && text.getLength() > 0;
  ::scene::visual::effects::billboard_pool& pool =
    ::scene::visual::effects::billboard_pool::get();

  for (int i = 0; i < m_glyph_count; ++i) {
    const glyph_info& g = m_glyphs[i];
    if (g.pool_slot < 0) {
      continue;
    }
    const float halfX = math::fmax(g.width * scale * 0.5f, 0.001f);
    const float halfY = math::fmax(g.height * scale * 0.5f, 0.001f);
    pool.set_slot(g.pool_slot,
                  anchor,
                  halfX,
                  halfY,
                  mode,
                  active,
                  m_font_tex,
                  g.uv,
                  color,
                  math::vec2(g.local_x * scale, -g.local_y * scale));
  }
  pool.upload_if_dirty();
}

void
text_label::build()
{
  ::scene::visual::effects::init_effects_visuals();
  rebuild_layout();
}

void
text_label::init()
{
  ::scene::visual::effects::init_effects_visuals();
  build();
}

void
text_label::uninit()
{
  release_glyphs();
  m_font_tex = NULL;
}

void
text_label::update_basis()
{
  sync_to_pool();
}

void
text_label::on_property_changed(bool silent)
{
  (void)silent;
}

void
text_label::update(const float dt)
{
  sync_to_pool();
  data::component::update(dt);
}

void
text_label::paused_update()
{
  sync_to_pool();
  data::component::paused_update();
}

} // namespace visual
} // namespace scene
