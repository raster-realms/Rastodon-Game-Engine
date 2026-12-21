#include "./billboard.h"

#include "../../../data/objects/object.h"
#include "../../../game/game.h"
#include "../../../geom/transform.h"
#include "../../scene.h"
#include "../effects/billboard_pool.h"
#include "../effects/effects.h"
#include "../effects/effects_util.h"

#include <string.h>

namespace scene {
namespace visual {

int
billboard::shader_mode_for(billboard_type type)
{
  return type == BILLBOARDTYPE_XY ? 1 : 0;
}

billboard::billboard_type
billboard::type_from_int(int mode)
{
  return mode > 0 ? BILLBOARDTYPE_XY : BILLBOARDTYPE_FACING;
}

billboard::billboard_type
billboard::type_from_json_mode(const char* modeStr)
{
  if (modeStr == NULL || modeStr[0] == '\0') {
    return BILLBOARDTYPE_FACING;
  }
  if (strcmp(modeStr, "axis_z") == 0 || strcmp(modeStr, "axis_y") == 0) {
    return BILLBOARDTYPE_XY;
  }
  return BILLBOARDTYPE_FACING;
}

billboard::billboard()
  : mesh_instance()
  , enabled(true)
  , use_texture_aspect(false)
  , type(BILLBOARDTYPE_FACING)
  , size(1.0f)
  , m_albedo(NULL)
  , m_pool_slot(-1)
{
  m_drawable = NULL;
}

billboard::billboard(const billboard& orig)
  : mesh_instance(orig)
  , enabled(orig.enabled)
  , use_texture_aspect(orig.use_texture_aspect)
  , type(orig.type)
  , size(orig.size)
  , texture_path(orig.texture_path)
  , m_albedo(NULL)
  , m_pool_slot(-1)
{
  m_drawable = NULL;
}

billboard::~billboard()
{
  uninit();
}

void
billboard::set_texture(const char* path)
{
  texture_path = path != NULL ? path : "";
  m_albedo = ::scene::visual::effects::load_effects_texture(texture_path);
  sync_to_pool();
}

void
billboard::set_size(float newSize)
{
  size = math::fmax(newSize, 0.001f);
  sync_to_pool();
}

void
billboard::set_mode(billboard_type newMode)
{
  type = newMode;
  sync_to_pool();
}

gl::texture*
billboard::albedo() const
{
  return m_albedo;
}

math::vec3
billboard::world_pos() const
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return cVEC_ZERO;
  }
  return ctx->transform()->world().pos();
}

math::vec2
billboard::effective_half_sizes() const
{
  math::vec2 half = ::scene::visual::effects::quad_half_size(
    size, m_albedo, use_texture_aspect);
  if (ctx != NULL && ctx->transform().ref() != NULL) {
    const math::mat3& scl = ctx->transform()->world().scale();
    const float scaleFactor =
      math::fmax(math::fmax(scl.e00, scl.e11), scl.e22);
    half.x *= math::fmax(scaleFactor, 1.0f);
    half.y *= math::fmax(scaleFactor, 1.0f);
  }
  return half;
}

void
billboard::ensure_pool_slot()
{
  ::scene::visual::effects::init_effects_visuals();
  if (m_pool_slot >= 0) {
    return;
  }
  m_pool_slot = ::scene::visual::effects::billboard_pool::get().acquire(this);
}

void
billboard::sync_to_pool()
{
  ensure_pool_slot();
  if (m_pool_slot < 0) {
    return;
  }
  const math::vec2 half = effective_half_sizes();
  ::scene::visual::effects::billboard_pool::get().set_slot(
    m_pool_slot,
    world_pos(),
    half.x,
    half.y,
    shader_mode_for(type),
    enabled,
    m_albedo);
}

void
billboard::build()
{
  ensure_pool_slot();
  sync_to_pool();
}

void
billboard::init()
{
  ::scene::visual::effects::init_effects_visuals();
  build();
}

void
billboard::uninit()
{
  if (m_pool_slot >= 0) {
    ::scene::visual::effects::billboard_pool::get().release(m_pool_slot);
    m_pool_slot = -1;
  }
  m_albedo = NULL;
}

void
billboard::update_basis()
{
  sync_to_pool();
}

void
billboard::on_property_changed(bool silent)
{
  (void)silent;
}

void
billboard::update(const float dt)
{
  if (m_albedo == NULL && texture_path.getLength() > 0) {
    m_albedo = ::scene::visual::effects::load_effects_texture(texture_path);
  }
  sync_to_pool();
  data::component::update(dt);
}

void
billboard::paused_update()
{
  sync_to_pool();
  data::component::paused_update();
}

} // namespace visual
} // namespace scene
