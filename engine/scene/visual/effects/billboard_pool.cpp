#include "./billboard_pool.h"
#include <engine/rend/gl_constants.h>

#include "../../../gl.h"
#include "../../../macros.h"
#include "../meshes/meshinstance.h"
#include "../meshes/billboard.h"
#include "../meshes/text_label.h"

#include <math.h>
#include <string.h>

namespace scene {
namespace visual {
namespace effects {

billboard_pool&
billboard_pool::get()
{
  static billboard_pool pool;
  return pool;
}

billboard_pool::billboard_pool()
  : m_state(NULL)
  , m_extra(NULL)
  , m_glyph(NULL)
  , m_color(NULL)
  , m_local(NULL)
  , m_index(NULL)
  , m_list_dirty(true)
  , m_high(0)
  , m_free_count(0)
  , m_tex_count(0)
  , m_cursor(0)
  , m_inited(false)
  , m_dirty(false)
{
  memset(m_textures, 0, sizeof(m_textures));
  memset(m_tex_active_count, 0, sizeof(m_tex_active_count));
  memset(m_owners, 0, sizeof(m_owners));
  memset(m_batch_offset, 0, sizeof(m_batch_offset));
  memset(m_batch_count, 0, sizeof(m_batch_count));
  memset(m_list_key, 0, sizeof(m_list_key));
  clear_cpu();
}

billboard_pool::~billboard_pool()
{
  uninit();
}

void
billboard_pool::clear_cpu()
{
  memset(m_state_cpu, 0, sizeof(m_state_cpu));
  memset(m_extra_cpu, 0, sizeof(m_extra_cpu));
  memset(m_glyph_cpu, 0, sizeof(m_glyph_cpu));
  memset(m_color_cpu, 0, sizeof(m_color_cpu));
  memset(m_local_cpu, 0, sizeof(m_local_cpu));
  memset(m_index_cpu, 0, sizeof(m_index_cpu));
  memset(m_tex_active_count, 0, sizeof(m_tex_active_count));
  m_high = 0;
  m_list_dirty = true;
  for (int i = 0; i < MAX_BILLBOARD_POOL; ++i) {
    m_glyph_cpu[i] = math::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    m_color_cpu[i] = math::vec4(1.0f, 1.0f, 1.0f, 1.0f);
    m_free_stack[i] = MAX_BILLBOARD_POOL - 1 - i;
  }
  m_free_count = MAX_BILLBOARD_POOL;
}

bool
billboard_pool::ready() const
{
  return m_inited && m_state != NULL && m_extra != NULL && m_glyph != NULL &&
         m_color != NULL && m_local != NULL && m_index != NULL;
}

void
billboard_pool::ensure_gpu()
{
  if (m_state != NULL) {
    return;
  }

  gl::texture::tex_params nearest(
    rend::consts::WRAP_CLAMP_TO_EDGE, rend::consts::WRAP_CLAMP_TO_EDGE, rend::consts::FILTER_NEAREST, rend::consts::FILTER_NEAREST);

  m_state = new gl::texture("__billboard_pool_state",
                            BILLBOARD_TEX_W,
                            BILLBOARD_TEX_H,
                            rend::consts::RGBA,
                            rend::consts::RGBA32F,
                            rend::consts::FLOAT,
                            nearest);
  m_extra = new gl::texture("__billboard_pool_extra",
                            BILLBOARD_TEX_W,
                            BILLBOARD_TEX_H,
                            rend::consts::RGBA,
                            rend::consts::RGBA32F,
                            rend::consts::FLOAT,
                            nearest);
  m_glyph = new gl::texture("__billboard_pool_glyph",
                            BILLBOARD_TEX_W,
                            BILLBOARD_TEX_H,
                            rend::consts::RGBA,
                            rend::consts::RGBA32F,
                            rend::consts::FLOAT,
                            nearest);
  m_color = new gl::texture("__billboard_pool_color",
                            BILLBOARD_TEX_W,
                            BILLBOARD_TEX_H,
                            rend::consts::RGBA,
                            rend::consts::RGBA32F,
                            rend::consts::FLOAT,
                            nearest);
  m_local = new gl::texture("__billboard_pool_local",
                            BILLBOARD_TEX_W,
                            BILLBOARD_TEX_H,
                            rend::consts::RGBA,
                            rend::consts::RGBA32F,
                            rend::consts::FLOAT,
                            nearest);
  m_index = new gl::texture("__billboard_pool_index",
                            BILLBOARD_TEX_W,
                            BILLBOARD_TEX_H,
                            rend::consts::RGBA,
                            rend::consts::RGBA32F,
                            rend::consts::FLOAT,
                            nearest);
}

void
billboard_pool::init()
{
  ensure_gpu();
  m_inited = m_state != NULL && m_extra != NULL && m_glyph != NULL &&
             m_color != NULL && m_local != NULL && m_index != NULL;
  m_cursor = 0;
  m_dirty = true;
  clear_cpu();
  if (m_inited) {
    upload_state();
  }
}

void
billboard_pool::uninit()
{
  mSAFE_DELETE(m_state);
  mSAFE_DELETE(m_extra);
  mSAFE_DELETE(m_glyph);
  mSAFE_DELETE(m_color);
  mSAFE_DELETE(m_local);
  mSAFE_DELETE(m_index);
  m_inited = false;
  m_tex_count = 0;
  m_dirty = false;
  clear_cpu();
}

void
billboard_pool::begin_frame()
{
  if (!m_inited) {
    ensure_gpu();
    m_inited = m_state != NULL && m_extra != NULL && m_glyph != NULL &&
               m_color != NULL && m_local != NULL && m_index != NULL;
  }
}

void
billboard_pool::upload_state()
{
  if (!ready()) {
    return;
  }
  m_state->upload_sub_image(
    0, 0, BILLBOARD_TEX_W, BILLBOARD_TEX_H, m_state_cpu);
  m_extra->upload_sub_image(
    0, 0, BILLBOARD_TEX_W, BILLBOARD_TEX_H, m_extra_cpu);
  m_glyph->upload_sub_image(
    0, 0, BILLBOARD_TEX_W, BILLBOARD_TEX_H, m_glyph_cpu);
  m_color->upload_sub_image(
    0, 0, BILLBOARD_TEX_W, BILLBOARD_TEX_H, m_color_cpu);
  m_local->upload_sub_image(
    0, 0, BILLBOARD_TEX_W, BILLBOARD_TEX_H, m_local_cpu);
  m_dirty = false;
  m_list_dirty = true;
}

void
billboard_pool::build_draw_list(const math::vec3& camPos,
                                const math::vec3& camDir,
                                const math::vec3& camRight,
                                const math::vec3& camUp,
                                float tanX,
                                float tanY,
                                float margin,
                                bool cull)
{
  if (!ready()) {
    return;
  }
  const float key[14] = { camPos.x, camPos.y, camPos.z, camDir.x, camDir.y, camDir.z,           camUp.x,
                          camUp.y,  camUp.z,  tanX,     tanY,     margin,   cull ? 1.0f : 0.0f, (float)m_high };
  if (!m_list_dirty && memcmp(key, m_list_key, sizeof(key)) == 0) {
    return;
  }
  memcpy(m_list_key, key, sizeof(key));
  m_list_dirty = false;

  const float secX = sqrtf(1.0f + tanX * tanX);
  const float secY = sqrtf(1.0f + tanY * tanY);
  // which slots are visible, counted per texture
  static unsigned char visible[MAX_BILLBOARD_POOL];
  memset(m_batch_count, 0, sizeof(m_batch_count));
  for (int i = 0; i < m_high; ++i) {
    visible[i] = 0;
    const math::vec4& st = m_state_cpu[i];
    if (st.w <= 0.0f) {
      continue;
    }
    const int ti = (int)(m_extra_cpu[i].z + 0.5f);
    if (ti < 0 || ti >= MAX_BILLBOARD_TEXTURES) {
      continue;
    }
    if (cull) {
      // a sphere round the billboard (and a label's offset) against the
      // view cone, widened by the margin
      const math::vec4& ex = m_extra_cpu[i];
      const math::vec4& lo = m_local_cpu[i];
      const float r = math::fmax(ex.x, ex.w) + fabsf(lo.x) + fabsf(lo.y) + margin;
      const math::vec3 d = math::vec3(st.x, st.y, st.z) - camPos;
      const float z = d.dot(camDir);
      if (z < -r) {
        continue;
      }
      const float zc = math::fmax(z, 0.0f);
      if (fabsf(d.dot(camRight)) > zc * tanX + r * secX || fabsf(d.dot(camUp)) > zc * tanY + r * secY) {
        continue;
      }
    }
    visible[i] = 1;
    m_batch_count[ti] += 1;
  }
  int offset = 0;
  for (int t = 0; t < MAX_BILLBOARD_TEXTURES; ++t) {
    m_batch_offset[t] = offset;
    offset += m_batch_count[t];
  }
  int fill[MAX_BILLBOARD_TEXTURES];
  memcpy(fill, m_batch_offset, sizeof(fill));
  for (int i = 0; i < m_high; ++i) {
    if (visible[i] != 0) {
      const int ti = (int)(m_extra_cpu[i].z + 0.5f);
      m_index_cpu[fill[ti]++].x = (float)i;
    }
  }
  // only the rows that hold the list
  const int rows = (offset + BILLBOARD_TEX_W - 1) / BILLBOARD_TEX_W;
  if (rows > 0) {
    m_index->upload_sub_image(0, 0, BILLBOARD_TEX_W, rows, m_index_cpu);
  }
}

int
billboard_pool::batch_count(int textureIndex) const
{
  if (textureIndex < 0 || textureIndex >= MAX_BILLBOARD_TEXTURES) {
    return 0;
  }
  return m_batch_count[textureIndex];
}

void
billboard_pool::end_frame()
{
  if (m_dirty) {
    upload_state();
  }
}

void
billboard_pool::resync_fixed_screen_labels()
{
  void* seen[MAX_BILLBOARD_POOL];
  int seenCount = 0;
  for (int i = 0; i < MAX_BILLBOARD_POOL; ++i) {
    if (m_state_cpu[i].w <= 0.0f) {
      continue;
    }
    if (m_owners[i] == NULL) {
      continue;
    }
    void* owner = m_owners[i];
    bool dup = false;
    for (int s = 0; s < seenCount; ++s) {
      if (seen[s] == owner) {
        dup = true;
        break;
      }
    }
    if (dup) {
      continue;
    }
    if (seenCount < MAX_BILLBOARD_POOL) {
      seen[seenCount++] = owner;
    }
    ::scene::visual::mesh_instance* minst =
      static_cast<::scene::visual::mesh_instance*>(owner);
    ::scene::visual::text_label* label =
      mDYN_CAST(::scene::visual::text_label*, minst);
    if (label != NULL && label->fixed_screen_size) {
      label->sync_to_pool();
    }
  }
}

void
billboard_pool::upload_if_dirty()
{
  if (m_dirty) {
    upload_state();
  }
}

int
billboard_pool::register_texture(gl::texture* tex)
{
  if (tex == NULL) {
    return 0;
  }
  for (int i = 0; i < m_tex_count; ++i) {
    if (m_textures[i] == tex) {
      return i;
    }
  }
  if (m_tex_count >= MAX_BILLBOARD_TEXTURES) {
    // full: the place of one that no billboard shows any more
    for (int i = 0; i < m_tex_count; ++i) {
      if (m_tex_active_count[i] <= 0) {
        m_textures[i] = tex;
        return i;
      }
    }
    return 0;
  }
  m_textures[m_tex_count] = tex;
  return m_tex_count++;
}

// a slot's share of its texture's active count (+1 or -1), if it is active;
// kept up to date as slots change instead of recounting the pool
void
billboard_pool::count_slot(int slot, int delta)
{
  if (m_state_cpu[slot].w <= 0.0f) {
    return;
  }
  const int ti = (int)(m_extra_cpu[slot].z + 0.5f);
  if (ti >= 0 && ti < MAX_BILLBOARD_TEXTURES) {
    m_tex_active_count[ti] += delta;
  }
}

void
billboard_pool::refresh_texture_active_counts()
{
  memset(m_tex_active_count, 0, sizeof(m_tex_active_count));
  for (int i = 0; i < MAX_BILLBOARD_POOL; ++i) {
    if (m_state_cpu[i].w <= 0.0f) {
      continue;
    }
    const int ti = (int)(m_extra_cpu[i].z + 0.5f);
    if (ti >= 0 && ti < MAX_BILLBOARD_TEXTURES) {
      m_tex_active_count[ti] += 1;
    }
  }
}

int
billboard_pool::acquire(void* owner)
{
  if (!ready() || m_free_count <= 0) {
    return -1;
  }
  const int slot = m_free_stack[--m_free_count];
  m_high = slot + 1 > m_high ? slot + 1 : m_high;
  m_owners[slot] = owner;
  m_state_cpu[slot] = math::vec4();
  m_extra_cpu[slot] = math::vec4();
  m_glyph_cpu[slot] = math::vec4(0.0f, 0.0f, 1.0f, 1.0f);
  m_color_cpu[slot] = math::vec4(1.0f, 1.0f, 1.0f, 1.0f);
  m_local_cpu[slot] = math::vec4();
  m_dirty = true;
  return slot;
}

int
billboard_pool::spawn(const math::vec3& pos,
                      float halfSizeX,
                      float halfSizeY,
                      int mode,
                      gl::texture* albedo)
{
  const int slot = acquire(NULL);
  if (slot < 0) {
    return -1;
  }
  set_slot(slot, pos, halfSizeX, halfSizeY, mode, true, albedo);
  return slot;
}

void
billboard_pool::release(int slot)
{
  if (slot < 0 || slot >= MAX_BILLBOARD_POOL) {
    return;
  }
  if (m_state_cpu[slot].w <= 0.0f && m_owners[slot] == NULL) {
    return;
  }
  count_slot(slot, -1);
  m_state_cpu[slot] = math::vec4();
  m_extra_cpu[slot] = math::vec4();
  m_glyph_cpu[slot] = math::vec4(0.0f, 0.0f, 1.0f, 1.0f);
  m_color_cpu[slot] = math::vec4(1.0f, 1.0f, 1.0f, 1.0f);
  m_local_cpu[slot] = math::vec4();
  m_owners[slot] = NULL;
  m_free_stack[m_free_count++] = slot;
  m_dirty = true;
}

void
billboard_pool::set_crown(int slot, int shape, float middle)
{
  if (slot < 0 || slot >= MAX_BILLBOARD_POOL || m_state_cpu[slot].w <= 0.0f) {
    return;
  }
  m_local_cpu[slot].z = (float)shape;
  m_local_cpu[slot].w = middle;
  m_dirty = true;
}

void
billboard_pool::set_slot(int slot,
                         const math::vec3& pos,
                         float halfSizeX,
                         float halfSizeY,
                         int mode,
                         bool active,
                         gl::texture* albedo,
                         const math::vec4& glyphUv,
                         const math::vec4& tint,
                         const math::vec2& planeOffset)
{
  if (slot < 0 || slot >= MAX_BILLBOARD_POOL) {
    return;
  }
  const int texIndex = register_texture(albedo);
  count_slot(slot, -1);
  m_state_cpu[slot] = math::vec4(pos, active ? 1.0f : 0.0f);
  m_extra_cpu[slot] =
    math::vec4(math::fmax(halfSizeX, 0.001f),
               (float)mode,
               (float)texIndex,
               math::fmax(halfSizeY, 0.001f));
  m_glyph_cpu[slot] = glyphUv;
  m_color_cpu[slot] = tint;
  m_local_cpu[slot] =
    math::vec4(planeOffset.x, planeOffset.y, 0.0f, 0.0f);
  m_dirty = true;
  count_slot(slot, 1);
}

int
billboard_pool::texture_count() const
{
  return m_tex_count;
}

bool
billboard_pool::texture_batch_active(int textureIndex) const
{
  if (textureIndex < 0 || textureIndex >= MAX_BILLBOARD_TEXTURES) {
    return false;
  }
  return m_tex_active_count[textureIndex] > 0;
}

gl::texture*
billboard_pool::texture_at(int textureIndex) const
{
  if (textureIndex < 0 || textureIndex >= m_tex_count) {
    return NULL;
  }
  return m_textures[textureIndex];
}

void
billboard_pool::bind_draw(gl::shader* shader, int textureIndex)
{
  if (!ready() || shader == NULL) {
    return;
  }

  m_state->bind(0);
  m_extra->bind(1);
  m_glyph->bind(3);
  m_color->bind(4);
  m_local->bind(5);
  gl::shader::texsampler(shader->get_uniform_locat("uState"), 0);
  gl::shader::texsampler(shader->get_uniform_locat("uExtra"), 1);
  gl::shader::texsampler(shader->get_uniform_locat("uGlyph"), 3);
  gl::shader::texsampler(shader->get_uniform_locat("uColor"), 4);
  gl::shader::texsampler(shader->get_uniform_locat("uLocal"), 5);
  m_index->bind(6);
  gl::shader::texsampler(shader->get_uniform_locat("uIndex"), 6);
  gl::shader::uniform1i(shader->get_uniform_locat("uIndexBase"),
                        textureIndex >= 0 && textureIndex < MAX_BILLBOARD_TEXTURES ? m_batch_offset[textureIndex]
                                                                                    : 0);
  gl::shader::uniform1i(
    shader->get_uniform_locat("texWidth"), BILLBOARD_TEX_W);
  gl::shader::uniform1i(
    shader->get_uniform_locat("uFilterTexIndex"), textureIndex);

  gl::texture* albedo = texture_at(textureIndex);
  const int hasAlbedo = albedo != NULL ? 1 : 0;
  gl::shader::uniform1i(shader->get_uniform_locat("hasAlbedo"), hasAlbedo);
  if (albedo != NULL) {
    albedo->bind(2);
    gl::shader::texsampler(shader->get_uniform_locat("uAlbedo"), 2);
  }
}

} // namespace effects
} // namespace visual
} // namespace scene
