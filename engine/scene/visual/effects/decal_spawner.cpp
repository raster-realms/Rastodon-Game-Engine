#include "./decal_spawner.h"

#include "../../../data/objects/object.h"
#include "../../../geom/ray.h"
#include "../../../geom/transform.h"
#include "../../../physics/clock.h"
#include "../../scene.h"
#include "./decal_pool.h"
#include "./decal_visual.h"
#include "./effects.h"
#include "./effects_util.h"

namespace scene {
namespace visual {
namespace effects {

namespace {

math::basis
projector_volume_basis(const math::basis& world,
                       const float size,
                       const float range,
                       gl::texture* albedo,
                       const bool use_texture_aspect)
{
  math::vec3 dir = world.dir();
  if (dir.length2() < 1e-8f) {
    dir = cGLOBAL_VEC_FORWARD;
  } else {
    dir = dir.normal();
  }
  const float length = math::fmax(range, 0.05f);
  const float halfLen = length * 0.5f;
  const math::vec2 half = quad_half_size(size, albedo, use_texture_aspect);

  math::basis basis;
  basis.set_pos(world.pos() + dir * halfLen);
  basis.set_rot(world.rot());
  basis.set_scale(math::mat3(math::vec3(half.x, halfLen, half.y)));
  return basis;
}

} // namespace

decal_spawner::decal_spawner()
  : data::component((uint32)data::component_type::COMP_DECALSPAWNER)
  , enabled(true)
  , use_texture_aspect(false)
  , size(0.5f)
  , range(16.0f)
  , lifetime(4.0f)
  , spawn_interval(0.35f)
  , m_spawn_accum(0.0f)
  , m_albedo(NULL)
{
}

decal_spawner::decal_spawner(const decal_spawner& orig)
  : data::component(orig)
  , enabled(orig.enabled)
  , use_texture_aspect(orig.use_texture_aspect)
  , size(orig.size)
  , range(orig.range)
  , lifetime(orig.lifetime)
  , spawn_interval(orig.spawn_interval)
  , m_spawn_accum(0.0f)
  , m_albedo(NULL)
{
  ctx = NULL;
  set_texture(orig.texture_path.cstr());
}

decal_spawner::~decal_spawner()
{
  uninit();
}

math::vec3
decal_spawner::sample_world_pos() const
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return cVEC_ZERO;
  }
  return ctx->transform()->world().pos();
}

void
decal_spawner::set_texture(const char* path)
{
  texture_path = path != NULL ? path : "";
  m_albedo = load_effects_texture(texture_path);
}

gl::texture*
decal_spawner::albedo() const
{
  return m_albedo;
}

bool
decal_spawner::try_spawn_decal()
{
  if (!enabled || ctx == NULL) {
    return false;
  }
  if (!are_effects_visuals_ready()) {
    init_effects_visuals();
    if (!are_effects_visuals_ready()) {
      return false;
    }
  }

  ::scene::scene* scn = scene_for_object(ctx);
  if (scn == NULL) {
    return false;
  }

  register_with_scene(scn);
  decal_pool::get().ensure(scn);

  geom::transform* tr = ctx->transform().ref();
  if (tr == NULL) {
    return false;
  }
  tr->recompute_transform(false);

  const math::basis volume =
    projector_volume_basis(tr->world(), size, range, m_albedo, use_texture_aspect);
  return decal_pool::get().spawn(volume, lifetime, m_albedo);
}

void
decal_spawner::init()
{
}

void
decal_spawner::uninit()
{
  m_spawn_accum = 0.0f;
}

void
decal_spawner::update(const float dt)
{
  if (!enabled) {
    return;
  }
  if (!are_effects_visuals_ready()) {
    init_effects_visuals();
    if (!are_effects_visuals_ready()) {
      return;
    }
  }

  if (m_albedo == NULL && texture_path.getLength() > 0) {
    set_texture(texture_path.cstr());
  }

  ::scene::scene* scn = scene_for_object(ctx);
  if (scn != NULL) {
    register_with_scene(scn);
  }

  if (spawn_interval <= 0.0f) {
    return;
  }

  m_spawn_accum += dt;
  while (m_spawn_accum >= spawn_interval) {
    m_spawn_accum -= spawn_interval;
    try_spawn_decal();
  }
}

void
decal_spawner::paused_update()
{
  float dt = (float)physics::clock::global.dt;
  if (dt <= 1e-3f) {
    dt = 1.0f / 60.0f;
  }
  update(dt);
}

void
decal_spawner::to_json(data::json::object* changes_obj)
{
  if (!enabled) {
    (*changes_obj)["enabled"] = data::json::value(false);
  }
  if (size != 0.5f) {
    (*changes_obj)["size"] = data::json::value(size);
  }
  if (use_texture_aspect) {
    (*changes_obj)["use_texture_aspect"] = data::json::value(true);
  }
  if (range != 16.0f) {
    (*changes_obj)["range"] = data::json::value(range);
  }
  if (lifetime != 4.0f) {
    (*changes_obj)["lifetime"] = data::json::value(lifetime);
  }
  if (spawn_interval != 0.35f) {
    (*changes_obj)["spawn_interval"] = data::json::value(spawn_interval);
  }
  if (texture_path.getLength() > 0) {
    (*changes_obj)["texture"] = data::json::value(texture_path.cstr());
  }
}

void
decal_spawner::from_json(data::json::object* changes_obj)
{
  if ((*changes_obj)["enabled"].type() == data::json::value::TYPE_BOOLEAN) {
    enabled = (*changes_obj)["enabled"].unwrap<bool>();
  }
  if ((*changes_obj)["size"].type() == data::json::value::TYPE_NUMBER) {
    size = (float)(*changes_obj)["size"].unwrap<double>();
  }
  if ((*changes_obj)["use_texture_aspect"].type() ==
      data::json::value::TYPE_BOOLEAN) {
    use_texture_aspect = (*changes_obj)["use_texture_aspect"].unwrap<bool>();
  }
  if ((*changes_obj)["range"].type() == data::json::value::TYPE_NUMBER) {
    range = (float)(*changes_obj)["range"].unwrap<double>();
  }
  if ((*changes_obj)["lifetime"].type() == data::json::value::TYPE_NUMBER) {
    lifetime = (float)(*changes_obj)["lifetime"].unwrap<double>();
  }
  if ((*changes_obj)["spawn_interval"].type() ==
      data::json::value::TYPE_NUMBER) {
    spawn_interval = (float)(*changes_obj)["spawn_interval"].unwrap<double>();
  }
  if ((*changes_obj)["texture"].type() == data::json::value::TYPE_STRING) {
    set_texture((*changes_obj)["texture"].unwrap<structs::string>().cstr());
  }
}

} // namespace effects
} // namespace visual
} // namespace scene
