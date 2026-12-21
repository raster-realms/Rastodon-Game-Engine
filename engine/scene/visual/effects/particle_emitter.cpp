#include "./particle_emitter.h"

#include "../../../data/objects/object.h"
#include "../../../geom/transform.h"
#include "../../../math/functions.h"
#include "../../../physics/clock.h"
#include "../../scene.h"
#include "./effects.h"
#include "./effects_util.h"
#include "./particle_pool.h"

namespace scene {
namespace visual {
namespace effects {

particle_emitter::particle_emitter()
  : data::component((uint32)data::component_type::COMP_PARTICLE_EMITTER)
  , enabled(true)
  , use_texture_aspect(false)
  , spawn_rate(24.0f)
  , particle_lifetime(0.75f)
  , spawn_radius(0.05f)
  , velocity(0.0f, 1.0f, 0.0f)
  , velocity_spread(0.15f)
  , spin(2.0f)
  , size(0.35f)
  , m_spawn_accum(0.0f)
  , m_albedo(NULL)
{
}

particle_emitter::particle_emitter(const particle_emitter& orig)
  : data::component(orig)
  , enabled(orig.enabled)
  , use_texture_aspect(orig.use_texture_aspect)
  , spawn_rate(orig.spawn_rate)
  , particle_lifetime(orig.particle_lifetime)
  , spawn_radius(orig.spawn_radius)
  , velocity(orig.velocity)
  , velocity_spread(orig.velocity_spread)
  , spin(orig.spin)
  , size(orig.size)
  , m_spawn_accum(0.0f)
  , m_albedo(NULL)
{
  set_texture(orig.texture_path.cstr());
}

particle_emitter::~particle_emitter()
{
  uninit();
}

math::vec3
particle_emitter::sample_world_pos() const
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return cVEC_ZERO;
  }
  return ctx->transform()->world().pos();
}

void
particle_emitter::set_texture(const char* path)
{
  texture_path = path != NULL ? path : "";
  m_albedo = load_effects_texture(texture_path);
}

gl::texture*
particle_emitter::albedo() const
{
  return m_albedo;
}

void
particle_emitter::paused_update()
{
  float dt = (float)physics::clock::global.dt;
  if (dt <= 1e-3f) {
    dt = 1.0f / 60.0f;
  }
  emit(dt);
}

void
particle_emitter::init()
{
}

void
particle_emitter::uninit()
{
  m_spawn_accum = 0.0f;
}

void
particle_emitter::update(const float dt)
{
  emit(dt);
}

void
particle_emitter::emit(const float dt)
{
  if (!enabled || effects_paused()) {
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

  particle_pool& pool = particle_pool::get();
  const int albedoSlot = pool.albedo_slot(m_albedo);

  if (spawn_rate <= 0.0f || dt <= 0.0f) {
    return;
  }

  m_spawn_accum += spawn_rate * dt;
  const math::vec2 half = quad_half_size(size, m_albedo, use_texture_aspect);
  const math::vec3 origin = sample_world_pos();
  while (m_spawn_accum >= 1.0f) {
    m_spawn_accum -= 1.0f;
    const float rx = (math::randf() - 0.5f) * 2.0f * spawn_radius;
    const float ry = (math::randf() - 0.5f) * 2.0f * spawn_radius;
    const float rz = (math::randf() - 0.5f) * 2.0f * spawn_radius;
    const float jx = (math::randf() - 0.5f) * 2.0f * velocity_spread;
    const float jy = (math::randf() - 0.5f) * 2.0f * velocity_spread;
    const float jz = (math::randf() - 0.5f) * 2.0f * velocity_spread;
    pool.spawn(origin + math::vec3(rx, ry, rz),
               velocity + math::vec3(jx, jy, jz),
               particle_lifetime,
               math::randf() * 6.2831853f,
               spin,
               half.x,
               half.y,
               albedoSlot,
               fall,
               air_drag);
  }
}

void
particle_emitter::to_json(data::json::object* changes_obj)
{
  if (!enabled) {
    (*changes_obj)["enabled"] = data::json::value(false);
  }
  if (spawn_rate != 24.0f) {
    (*changes_obj)["spawn_rate"] = data::json::value(spawn_rate);
  }
  if (particle_lifetime != 0.75f) {
    (*changes_obj)["particle_lifetime"] = data::json::value(particle_lifetime);
  }
  if (spawn_radius != 0.05f) {
    (*changes_obj)["spawn_radius"] = data::json::value(spawn_radius);
  }
  if (velocity.x != 0.0f) {
    (*changes_obj)["vel_x"] = data::json::value(velocity.x);
  }
  if (velocity.y != 1.0f) {
    (*changes_obj)["vel_y"] = data::json::value(velocity.y);
  }
  if (velocity.z != 0.0f) {
    (*changes_obj)["vel_z"] = data::json::value(velocity.z);
  }
  if (velocity_spread != 0.15f) {
    (*changes_obj)["velocity_spread"] = data::json::value(velocity_spread);
  }
  if (spin != 2.0f) {
    (*changes_obj)["spin"] = data::json::value(spin);
  }
  if (size != 0.35f) {
    (*changes_obj)["size"] = data::json::value(size);
  }
  if (use_texture_aspect) {
    (*changes_obj)["use_texture_aspect"] = data::json::value(true);
  }
  if (texture_path.getLength() > 0) {
    (*changes_obj)["texture"] = data::json::value(texture_path.cstr());
  }
}

void
particle_emitter::from_json(data::json::object* changes_obj)
{
  if ((*changes_obj)["enabled"].type() == data::json::value::TYPE_BOOLEAN) {
    enabled = (*changes_obj)["enabled"].unwrap<bool>();
  }
  if ((*changes_obj)["spawn_rate"].type() == data::json::value::TYPE_NUMBER) {
    spawn_rate = (float)(*changes_obj)["spawn_rate"].unwrap<double>();
  }
  if ((*changes_obj)["particle_lifetime"].type() ==
      data::json::value::TYPE_NUMBER) {
    particle_lifetime =
      (float)(*changes_obj)["particle_lifetime"].unwrap<double>();
  }
  if ((*changes_obj)["spawn_radius"].type() == data::json::value::TYPE_NUMBER) {
    spawn_radius = (float)(*changes_obj)["spawn_radius"].unwrap<double>();
  }
  if ((*changes_obj)["vel_x"].type() == data::json::value::TYPE_NUMBER) {
    velocity.x = (float)(*changes_obj)["vel_x"].unwrap<double>();
  }
  if ((*changes_obj)["vel_y"].type() == data::json::value::TYPE_NUMBER) {
    velocity.y = (float)(*changes_obj)["vel_y"].unwrap<double>();
  }
  if ((*changes_obj)["vel_z"].type() == data::json::value::TYPE_NUMBER) {
    velocity.z = (float)(*changes_obj)["vel_z"].unwrap<double>();
  }
  if ((*changes_obj)["velocity_spread"].type() ==
      data::json::value::TYPE_NUMBER) {
    velocity_spread = (float)(*changes_obj)["velocity_spread"].unwrap<double>();
  }
  if ((*changes_obj)["spin"].type() == data::json::value::TYPE_NUMBER) {
    spin = (float)(*changes_obj)["spin"].unwrap<double>();
  }
  if ((*changes_obj)["size"].type() == data::json::value::TYPE_NUMBER) {
    size = (float)(*changes_obj)["size"].unwrap<double>();
  }
  if ((*changes_obj)["use_texture_aspect"].type() ==
      data::json::value::TYPE_BOOLEAN) {
    use_texture_aspect = (*changes_obj)["use_texture_aspect"].unwrap<bool>();
  }
  if ((*changes_obj)["texture"].type() == data::json::value::TYPE_STRING) {
    set_texture((*changes_obj)["texture"].unwrap<structs::string>().cstr());
  }
}

} // namespace effects
} // namespace visual
} // namespace scene
