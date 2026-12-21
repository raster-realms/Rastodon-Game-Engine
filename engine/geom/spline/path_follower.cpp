#include "./path_follower.h"

#include <atomic>

#include "../../data/objects/object.h"
#include "../../data/objects/og/og_instance.h"
#include "../../geom/transform.h"
#include "../../math/functions.h"
#include "../../math/quat.h"
#include "../../scene.h"
#include "./spline_ctl.h"

namespace geom {
namespace spline {

static const float cNO_ACCEL = 1e-4f;

// (the objects of an og file are made in a thread)
static std::atomic<int> s_count(0);

int
path_follower::count()
{
  return s_count;
}

path_follower::path_follower()
  : data::component((uint32)data::component_type::COMP_PATH_FOLLOWER)
  , path_id(data::NULL_GOID)
  , mode(FOLLOW_ONCE)
  , speed(1.0f)
  , accel(0.0f)
  , decel(0.0f)
  , current_speed(1.0f)
  , distance(0.0f)
  , direction(1.0f)
  , m_active(true)
{
  s_count++;
}

path_follower::path_follower(const path_follower& orig)
  : data::component(orig)
  , path_id(orig.path_id)
  , mode(orig.mode)
  , speed(orig.speed)
  , accel(orig.accel)
  , decel(orig.decel)
  , current_speed(orig.current_speed)
  , distance(orig.distance)
  , direction(orig.direction)
  , m_active(orig.m_active)
{
  ctx = NULL;
  s_count++;
}

path_follower::~path_follower()
{
  s_count--;
}

data::game_object*
path_follower::path_object() const
{
  if (path_id.graph == NULL || path_id.i == cNPOS ||
      path_id.i >= (_size)path_id.graph->objects().size()) {
    return NULL;
  }
  return path_id.graph->objects()[path_id.i];
}

void
path_follower::set_path_object(data::game_object* obj)
{
  path_id = obj != NULL ? data::g_object_id(obj->id.i, obj->id.graph)
                        : data::NULL_GOID;
}

spline_ctl*
path_follower::path_spline() const
{
  data::game_object* obj = path_object();
  if (obj == NULL || obj->spline().ref() == NULL) {
    return NULL;
  }
  if (obj->transform().ref() != NULL) {
    obj->transform()->refresh_world();
  }
  obj->spline()->sync_transform();
  return obj->spline().ref();
}

void
path_follower::set_active(bool active)
{
  if (active && !m_active) {
    spline_ctl* path = path_spline();
    const float pathLength =
      path != NULL ? (float)path->computer.calculate_length() : 0.0f;
    if (mode == FOLLOW_ONCE && pathLength > 0.0f) {
      if (direction >= 0.0f && distance >= pathLength - 1e-4f) {
        distance = 0.0f;
      } else if (direction < 0.0f && distance <= 1e-4f) {
        distance = pathLength;
      }
    }
    current_speed = accel > cNO_ACCEL ? 0.0f : speed;
  }
  m_active = active;
}

void
path_follower::set_speed(float newSpeed)
{
  speed = newSpeed;
  if (accel <= cNO_ACCEL) {
    current_speed = speed;
  }
}

void
path_follower::set_direction(float newDirection)
{
  direction = newDirection < 0.0f ? -1.0f : 1.0f;
}

void
path_follower::change_speed(float dt, float path_length)
{
  float target = speed;
  if (mode != FOLLOW_LOOP && decel > cNO_ACCEL) {
    const float remaining =
      direction >= 0.0f ? path_length - distance : distance;
    const float stopDistance = (current_speed * current_speed) / (2.0f * decel);
    if (remaining <= stopDistance) {
      target = 0.0f;
    }
  }

  if (current_speed < target && accel > cNO_ACCEL) {
    current_speed = math::clamp(current_speed + accel * dt, 0.0f, target);
  } else if (current_speed > target && decel > cNO_ACCEL) {
    current_speed = math::fmax(target, current_speed - decel * dt);
  } else {
    current_speed = target;
  }
}

static float
wrap_distance(float distance, float path_length)
{
  while (distance < 0.0f) {
    distance += path_length;
  }
  while (distance > path_length) {
    distance -= path_length;
  }
  return distance;
}

void
path_follower::change_distance(float dt, float path_length)
{
  distance += current_speed * direction * dt;

  if (mode == FOLLOW_LOOP) {
    distance = wrap_distance(distance, path_length);
    return;
  }
  if (distance > 0.0f && distance < path_length) {
    return;
  }
  const bool atStart = distance <= 0.0f;
  distance = atStart ? 0.0f : path_length;
  if (mode == FOLLOW_PINGPONG) {
    direction = atStart ? 1.0f : -1.0f;
    if (decel > cNO_ACCEL) {
      current_speed = 0.0f;
    }
  } else {
    m_active = false;
    current_speed = 0.0f;
  }
}

// The y of the object looks along the path.
static math::quat
quat_facing(const math::vec3& direction)
{
  const math::vec3 forward = direction.normal();
  math::vec3 right = forward.cross(cGLOBAL_VEC_UP);
  if (right.length2() < 1e-8f) {
    right = forward.cross(cGLOBAL_VEC_SIDE);
    if (right.length2() < 1e-8f) {
      right = cGLOBAL_VEC_SIDE;
    }
  }
  right = right.normal();

  math::mat4 rotmat;
  rotmat.identity();
  rotmat.right() = math::vec4(right, 0.0f);
  rotmat.up() = math::vec4(forward, 0.0f);
  rotmat.dir() = math::vec4(right.cross(forward).normal(), 0.0f);
  return rotmat.getRot().normal();
}

static spline_sample
sample_at(spline_ctl* path, float distance)
{
  const double percent = path->computer.travel(0.0, distance);
  return path->computer.evaluate(math::clamp(percent, 0.0, 1.0));
}

void
path_follower::place_object(spline_ctl* path, float path_length)
{
  const spline_sample here = sample_at(path, distance);

  // A point a bit further on gives a smoother turn than the direction here.
  math::vec3 travel = here.forward * direction;
  const float look =
    math::fmax(0.05f, math::fmax(current_speed, speed) * 0.05f);
  float lookDistance = distance + look * direction;
  if (mode == FOLLOW_LOOP) {
    lookDistance = wrap_distance(lookDistance, path_length);
  } else {
    lookDistance = math::clamp(lookDistance, 0.0f, path_length);
  }
  const math::vec3 delta =
    sample_at(path, lookDistance).position - here.position;
  if (delta.length2() > 1e-8f) {
    travel = delta;
  }

  geom::transform* tr = ctx->transform().ref();
  tr->set_world_pose(here.position,
                     travel.length2() > 1e-8f ? quat_facing(travel) : *tr->rot);

  ctx->set_is_updated();
  if (ctx->drawable_inst().ref() != NULL) {
    ctx->drawable_inst()->update_basis();
  }
  if (ctx->og_instance().ref() != NULL) {
    ctx->og_instance()->sync_instance_transforms();
  }
}

void
path_follower::move(float dt)
{
  if (!m_active || ctx == NULL || ctx->transform().ref() == NULL) {
    return;
  }
  spline_ctl* path = path_spline();
  if (path == NULL) {
    return;
  }
  const float pathLength = (float)path->computer.calculate_length();
  if (pathLength <= 0.0f) {
    return;
  }
  change_speed(dt, pathLength);
  change_distance(dt, pathLength);
  place_object(path, pathLength);
}

void
path_follower::to_json(data::json::object* changes_obj)
{
  data::json::object& obj = (*changes_obj);
  if (path_object() != NULL) {
    data::json::to_json(path_id, &obj["path_object"]);
  }
  obj["mode"] = data::json::value((int)mode);
  obj["speed"] = data::json::value(speed);
  obj["accel"] = data::json::value(accel);
  obj["decel"] = data::json::value(decel);
  obj["direction"] = data::json::value(direction);
  obj["distance"] = data::json::value(distance);
  obj["active"] = data::json::value(m_active);
}

static void
read_number(data::json::object& from, const char* key, float& to)
{
  data::json::value& val = from[key];
  if (val.type() == data::json::value::TYPE_NUMBER) {
    to = (float)val.unwrap<data::json::number>();
  }
}

void
path_follower::from_json(data::json::object* changes_obj)
{
  data::json::object& obj = (*changes_obj);

  // the id, or only its number
  data::json::value* idVal = &obj["path_object"];
  if (idVal->type() == data::json::value::TYPE_ARRAY) {
    data::json::array& parts = idVal->unwrap<data::json::array>();
    idVal = parts.size() > 0 ? &parts[0] : NULL;
  }
  if (idVal != NULL && idVal->type() == data::json::value::TYPE_NUMBER) {
    const int index = (int)idVal->unwrap<data::json::number>();
    path_id = index >= 0 && ctx != NULL
                ? data::g_object_id((_size)index, ctx->id.graph)
                : data::NULL_GOID;
  }

  float number = (float)mode;
  read_number(obj, "mode", number);
  mode = (follow_mode)(int)number;
  read_number(obj, "accel", accel);
  read_number(obj, "decel", decel);
  read_number(obj, "distance", distance);
  read_number(obj, "direction", number = direction);
  set_direction(number);
  read_number(obj, "speed", number = speed);
  set_speed(number);

  data::json::value& activeVal = obj["active"];
  if (activeVal.type() == data::json::value::TYPE_BOOLEAN) {
    m_active = activeVal.unwrap<bool>();
  } else {
    number = 0.0f;
    read_number(obj, "active", number);
    m_active = number != 0.0f;
  }
}

} // namespace spline
} // namespace geom
