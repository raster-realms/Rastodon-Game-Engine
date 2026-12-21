#include "./decal_pool.h"

#include "../../scene.h"
#include "./decal_instance.h"
#include "./decal_visual.h"
#include "./effects.h"

namespace scene {
namespace visual {
namespace effects {

decal_pool&
decal_pool::get()
{
  static decal_pool pool;
  return pool;
}

decal_pool::decal_pool()
  : m_scene(NULL)
  , m_drawlist(NULL)
  , m_cursor(0)
  , m_inited(false)
{
  for (int i = 0; i < MAX_DECAL_POOL; i++) {
    m_slots[i] = NULL;
  }
}

decal_pool::~decal_pool()
{
  uninit();
}

void
decal_pool::clear_slots()
{
  for (int i = 0; i < MAX_DECAL_POOL; i++) {
    mSAFE_DELETE(m_slots[i]);
  }
  m_cursor = 0;
  m_scene = NULL;
  m_drawlist = NULL;
}

void
decal_pool::init()
{
  m_inited = true;
}

void
decal_pool::uninit()
{
  clear_slots();
  m_inited = false;
}

void
decal_pool::reset_scene(scene* scene)
{
  if (m_scene != NULL && scene != NULL && m_scene != scene) {
    return;
  }
  clear_slots();
}

void
decal_pool::ensure(scene* scene)
{
  if (!m_inited || scene == NULL) {
    return;
  }
  if (!are_effects_visuals_ready()) {
    init_effects_visuals();
    if (!are_effects_visuals_ready()) {
      return;
    }
  }

  if (m_scene != NULL && m_scene != scene) {
    clear_slots();
  }

  ::scene::visual::drawlist* drawlist = scene->get_drawlist(
    decal_visual::instance(), MAX_DECAL_POOL);
  if (drawlist == NULL) {
    return;
  }
  drawlist->call_on_instance_draw = true;

  if (m_slots[0] != NULL && m_drawlist == drawlist && m_scene == scene) {
    return;
  }

  if (m_slots[0] != NULL) {
    clear_slots();
  }

  for (int i = 0; i < MAX_DECAL_POOL; i++) {
    m_slots[i] = new decal_instance(*drawlist);
    m_slots[i]->hide();
  }
  m_scene = scene;
  m_drawlist = drawlist;
  m_cursor = 0;
}

bool
decal_pool::spawn(const math::basis& basis, float lifetime, gl::texture* albedo)
{
  return spawn(basis, lifetime, albedo, 1.0f, 0.0f, math::vec4(1.0f, 1.0f, 0.0f, 0.0f));
}

bool
decal_pool::spawn(const math::basis& basis,
                  float lifetime,
                  gl::texture* albedo,
                  float strength,
                  float fadeTime,
                  const math::vec4& uv)
{
  if (m_scene == NULL || m_slots[0] == NULL) {
    return false;
  }

  // the next slot round the ring that isn't pinned
  decal_instance* inst = NULL;
  for (int tries = 0; tries < MAX_DECAL_POOL && inst == NULL; ++tries) {
    decal_instance* cand = m_slots[m_cursor];
    m_cursor = (m_cursor + 1) % MAX_DECAL_POOL;
    if (cand != NULL && !cand->pinned) {
      inst = cand;
    }
  }
  if (inst == NULL) {
    return false;
  }

  inst->lifetime = lifetime;
  inst->alpha = 1.0f;
  inst->albedo = albedo;
  inst->strength = strength;
  inst->fade_time = fadeTime;
  inst->uv = uv;
  // show first: a decal never shown yet has no draw list slot, and the
  // basis set before that would be dropped (it would draw at the origin)
  inst->show();
  inst->set_world_basis(basis);
  return true;
}

void
decal_pool::clear_active()
{
  for (int i = 0; i < MAX_DECAL_POOL; i++) {
    if (m_slots[i] == NULL) {
      continue;
    }
    m_slots[i]->alpha = 0.0f;
    m_slots[i]->pinned = false;
    m_slots[i]->hide();
  }
  m_cursor = 0;
}

int
decal_pool::spawn_pinned(const math::basis& basis, gl::texture* albedo, float strength, const math::vec4& uv)
{
  if (m_scene == NULL || m_slots[0] == NULL) {
    return -1;
  }
  // from the top of the ring down, away from where the marks are laid
  for (int i = MAX_DECAL_POOL - 1; i >= 0; --i) {
    decal_instance* inst = m_slots[i];
    if (inst == NULL || inst->pinned) {
      continue;
    }
    inst->pinned = true;
    inst->lifetime = 1.0f;
    inst->alpha = 1.0f;
    inst->albedo = albedo;
    inst->strength = strength;
    inst->fade_time = 0.0f;
    inst->uv = uv;
    inst->show();
    inst->set_world_basis(basis);
    return i;
  }
  return -1;
}

void
decal_pool::move_pinned(int slot, const math::basis& basis, float strength)
{
  if (slot < 0 || slot >= MAX_DECAL_POOL || m_slots[slot] == NULL || !m_slots[slot]->pinned) {
    return;
  }
  m_slots[slot]->strength = strength;
  m_slots[slot]->set_world_basis(basis);
}

void
decal_pool::release_pinned(int slot)
{
  if (slot < 0 || slot >= MAX_DECAL_POOL || m_slots[slot] == NULL || !m_slots[slot]->pinned) {
    return;
  }
  m_slots[slot]->pinned = false;
  m_slots[slot]->alpha = 0.0f;
  m_slots[slot]->hide();
}

void
decal_pool::update(const float dt)
{
  if (m_slots[0] == NULL) {
    return;
  }
  for (int i = 0; i < MAX_DECAL_POOL; i++) {
    if (m_slots[i] != NULL) {
      m_slots[i]->update(dt);
    }
  }
}

} // namespace effects
} // namespace visual
} // namespace scene
