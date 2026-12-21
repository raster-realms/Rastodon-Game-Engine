#include "./particle_pool.h"
#include <engine/rend/gl_constants.h>

#include "../../../gl.h"
#include "../../../macros.h"
#include "../../../physics/clock.h"

#include <string.h>

namespace scene {
namespace visual {
namespace effects {

particle_pool&
particle_pool::get()
{
  static particle_pool pool;
  return pool;
}

particle_pool::particle_pool()
  : gravity(0.0f, 0.0f, 0.0f)
  , m_poslife(NULL)
  , m_velrot(NULL)
  , m_extra(NULL)
  , m_cursor(0)
  , m_inited(false)
  , m_dirty(false)
{
  for (int i = 0; i < PARTICLE_ALBEDO_SLOTS; ++i) {
    m_albedos[i] = NULL;
  }
  clear_cpu();
}

particle_pool::~particle_pool()
{
  uninit();
}

void
particle_pool::clear_cpu()
{
  memset(m_pl, 0, sizeof(m_pl));
  memset(m_vr, 0, sizeof(m_vr));
  memset(m_ex, 0, sizeof(m_ex));
  memset(m_fall, 0, sizeof(m_fall));
}

bool
particle_pool::ready() const
{
  return m_inited && m_poslife != NULL && m_velrot != NULL && m_extra != NULL;
}

gl::texture*
particle_pool::poslife_tex() const
{
  return m_poslife;
}

gl::texture*
particle_pool::velrot_tex() const
{
  return m_velrot;
}

gl::texture*
particle_pool::extra_tex() const
{
  return m_extra;
}

void
particle_pool::ensure_gpu()
{
  if (m_poslife != NULL) {
    return;
  }

  gl::texture::tex_params nearest(
    rend::consts::WRAP_CLAMP_TO_EDGE, rend::consts::WRAP_CLAMP_TO_EDGE, rend::consts::FILTER_NEAREST, rend::consts::FILTER_NEAREST);

  m_poslife = new gl::texture("__particle_poslife",
                              PARTICLE_TEX_W,
                              PARTICLE_TEX_H,
                              rend::consts::RGBA,
                              rend::consts::RGBA32F,
                              rend::consts::FLOAT,
                              nearest);
  m_velrot = new gl::texture("__particle_velrot",
                             PARTICLE_TEX_W,
                             PARTICLE_TEX_H,
                             rend::consts::RGBA,
                             rend::consts::RGBA32F,
                             rend::consts::FLOAT,
                             nearest);
  m_extra = new gl::texture("__particle_extra",
                            PARTICLE_TEX_W,
                            PARTICLE_TEX_H,
                            rend::consts::RGBA,
                            rend::consts::RGBA32F,
                            rend::consts::FLOAT,
                            nearest);
}

void
particle_pool::init()
{
  ensure_gpu();
  m_inited = m_poslife != NULL && m_velrot != NULL && m_extra != NULL;
  m_cursor = 0;
  m_dirty = true;
  clear_cpu();
  if (m_inited) {
    upload_state();
  }
}

void
particle_pool::uninit()
{
  mSAFE_DELETE(m_poslife);
  mSAFE_DELETE(m_velrot);
  mSAFE_DELETE(m_extra);
  for (int i = 0; i < PARTICLE_ALBEDO_SLOTS; ++i) {
    m_albedos[i] = NULL;
  }
  m_inited = false;
  m_cursor = 0;
  m_dirty = false;
  clear_cpu();
}

void
particle_pool::begin_frame()
{
  if (!m_inited) {
    ensure_gpu();
    m_inited = m_poslife != NULL && m_velrot != NULL && m_extra != NULL;
  }
}

void
particle_pool::spawn(const math::vec3& pos,
                     const math::vec3& vel,
                     float lifetime,
                     float rot,
                     float spin,
                     float halfSizeX,
                     float halfSizeY,
                     int albedoSlot,
                     float fall,
                     float airDrag)
{
  if (!ready() || lifetime <= 0.0f) {
    return;
  }

  const int slot = m_cursor;
  m_cursor = (m_cursor + 1) % MAX_PARTICLE_POOL;
  m_pl[slot] = math::vec4(pos, lifetime);
  m_vr[slot] = math::vec4(vel, rot);
  m_fall[slot] = math::vec2(fall, airDrag);
  m_ex[slot] = math::vec4(spin,
                          math::fmax(halfSizeX, 0.001f),
                          math::fmax(halfSizeY, 0.001f),
                          (float)albedoSlot);
  m_dirty = true;
}

int
particle_pool::albedo_slot(gl::texture* tex)
{
  if (tex == NULL) {
    return 0;
  }
  for (int i = 0; i < PARTICLE_ALBEDO_SLOTS; ++i) {
    if (m_albedos[i] == tex) {
      return i + 1;
    }
  }
  for (int i = 0; i < PARTICLE_ALBEDO_SLOTS; ++i) {
    if (m_albedos[i] == NULL) {
      m_albedos[i] = tex;
      return i + 1;
    }
  }
  // full: take a slot no live particle uses
  bool used[PARTICLE_ALBEDO_SLOTS + 1] = {};
  for (int p = 0; p < MAX_PARTICLE_POOL; ++p) {
    if (m_pl[p].w > 0.0f) {
      const int s = (int)(m_ex[p].w + 0.5f);
      if (s >= 0 && s <= PARTICLE_ALBEDO_SLOTS) {
        used[s] = true;
      }
    }
  }
  for (int i = 0; i < PARTICLE_ALBEDO_SLOTS; ++i) {
    if (!used[i + 1]) {
      m_albedos[i] = tex;
      return i + 1;
    }
  }
  return PARTICLE_ALBEDO_SLOTS; // all in use: share the last one
}

void
particle_pool::upload_state()
{
  if (!ready()) {
    return;
  }
  m_poslife->upload_sub_image(0, 0, PARTICLE_TEX_W, PARTICLE_TEX_H, m_pl);
  m_velrot->upload_sub_image(0, 0, PARTICLE_TEX_W, PARTICLE_TEX_H, m_vr);
  m_extra->upload_sub_image(0, 0, PARTICLE_TEX_W, PARTICLE_TEX_H, m_ex);
  m_dirty = false;
}

void
particle_pool::simulate()
{
  if (!ready()) {
    return;
  }

  float dt = (float)physics::clock::global.dt;
  if (dt <= 0.0f) {
    dt = 1.0f / 60.0f;
  }

  for (int i = 0; i < MAX_PARTICLE_POOL; ++i) {
    if (m_pl[i].w <= 0.0f) {
      continue;
    }
    m_vr[i].xyz() += gravity * dt;
    if (m_fall[i].x != 0.0f || m_fall[i].y != 0.0f) {
      m_vr[i].z -= 9.81f * m_fall[i].x * dt;
      m_vr[i].xyz() *= math::fmax(1.0f - m_fall[i].y * dt, 0.0f);
    }
    m_pl[i].xyz() += m_vr[i].xyz() * dt;
    m_vr[i].w += m_ex[i].x * dt;
    m_pl[i].w -= dt;
    if (m_pl[i].w <= 0.0f) {
      m_pl[i] = math::vec4();
      m_vr[i] = math::vec4();
      m_ex[i] = math::vec4();
      m_fall[i] = math::vec2();
    }
    m_dirty = true;
  }

  if (m_dirty) {
    upload_state();
  }
}

void
particle_pool::bind_draw(gl::shader* shader)
{
  if (!ready() || shader == NULL) {
    return;
  }

  m_poslife->bind(0);
  m_velrot->bind(1);
  m_extra->bind(2);
  gl::shader::texsampler(shader->get_uniform_locat("uPosLife"), 0);
  gl::shader::texsampler(shader->get_uniform_locat("uVelRot"), 1);
  gl::shader::texsampler(shader->get_uniform_locat("uExtra"), 2);
  gl::shader::uniform1i(shader->get_uniform_locat("texWidth"), PARTICLE_TEX_W);
  // each particle picks its texture by slot (units 3 and up)
  static const char* names[PARTICLE_ALBEDO_SLOTS] = {
    "uAlbedo1", "uAlbedo2", "uAlbedo3", "uAlbedo4", "uAlbedo5", "uAlbedo6", "uAlbedo7", "uAlbedo8",
  };
  for (int i = 0; i < PARTICLE_ALBEDO_SLOTS; ++i) {
    if (m_albedos[i] == NULL) {
      continue;
    }
    m_albedos[i]->bind(3 + i);
    const _size loc = shader->get_uniform_locat(names[i]);
    if (loc != cNPOS) {
      gl::shader::texsampler(loc, 3 + i);
    }
  }
}

} // namespace effects
} // namespace visual
} // namespace scene
