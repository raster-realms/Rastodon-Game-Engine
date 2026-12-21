#include "./object_physics.h"

#include "./object.h"
#include "./structs.h"

#include "../property.h"
#include "../../geom/boxes/obb.h"
#include "../../geom/cylinder.h"
#include "../../geom/sphere.h"
#include "../../geom/transform.h"
#include "../../physics/objects/body.h"
#include "../../physics/shapes/box.h"
#include "../../physics/shapes/sphere.h"
#include "../../physics/world/world.h"
#include "../../scene/scene.h"
#include "../../scene/scenenode.h"
#include "../../scene/visual/core/drawable_instance.h"
#include "../../scene/visual/meshes/mesh.h"
#include "../../scene/visual/meshes/meshinstance.h"

namespace data {

static physics::world*
world_of(game_object* obj)
{
  ::scene::scene* scene = NULL;
  if (obj->scene_node().ref() != NULL) {
    scene = obj->scene_node()->get_active_scene();
  }
  if (scene == NULL) {
    scene = ::scene::scene::active_scene;
  }
  return scene != NULL ? scene->physics_world() : NULL;
}

static math::vec3
scale_of(const math::basis& world)
{
  return math::vec3((world * math::vec3(1.0f, 0.0f, 0.0f) - world.pos()).length(),
                    (world * math::vec3(0.0f, 1.0f, 0.0f) - world.pos()).length(),
                    (world * math::vec3(0.0f, 0.0f, 1.0f) - world.pos()).length());
}

static physics::shape*
new_box(const math::vec3& half, const math::vec3& scale)
{
  // (a flat mesh still needs some thickness)
  return new physics::box(math::vec3(math::fmax(half.x * scale.x, 0.01f),
                                     math::fmax(half.y * scale.y, 0.01f),
                                     math::fmax(half.z * scale.z, 0.01f)));
}

static physics::shape*
new_shape_of(game_object* obj, const math::vec3& scale, math::vec3& offset)
{
  offset = math::vec3(0.0f);
  geom::collider* coll = obj->collider().ref();
  geom::sphere* sphere = mDYN_CAST(geom::sphere*, coll);
  if (sphere != NULL) {
    return new physics::sphere(
      sphere->radius * math::fmax(scale.x, math::fmax(scale.y, scale.z)));
  }
  geom::obb* box = mDYN_CAST(geom::obb*, coll);
  if (box != NULL) {
    return new_box(box->half_length(), scale);
  }
  geom::cylinder* cylinder = mDYN_CAST(geom::cylinder*, coll);
  if (cylinder != NULL) {
    return new_box(math::vec3(cylinder->radius,
                              cylinder->radius,
                              (cylinder->z_cap - cylinder->z_base) * 0.5f),
                   scale);
  }

  // the mesh: the box around it
  ::scene::visual::mesh_instance* minst =
    mDYN_CAST(::scene::visual::mesh_instance*, obj->drawable_inst().ref());
  if (minst == NULL || minst->get_mesh() == NULL ||
      minst->get_mesh()->meshdata.positions.size() == 0) {
    return NULL;
  }
  const structs::list<math::vec3>& points =
    minst->get_mesh()->meshdata.positions;
  math::vec3 lo = points[0], hi = points[0];
  for (_size i = 1; i < points.size(); ++i) {
    const math::vec3& p = points[i];
    lo = math::vec3(math::fmin(lo.x, p.x), math::fmin(lo.y, p.y), math::fmin(lo.z, p.z));
    hi = math::vec3(math::fmax(hi.x, p.x), math::fmax(hi.y, p.y), math::fmax(hi.z, p.z));
  }
  offset = (lo + hi) * 0.5f;
  offset = math::vec3(offset.x * scale.x, offset.y * scale.y, offset.z * scale.z);
  return new_box((hi - lo) * 0.5f, scale);
}

bool
create_object_body(game_object* obj, const json::object& settings)
{
  if (obj == NULL || obj->transform().ref() == NULL ||
      obj->collider().ref() == NULL) {
    return false;
  }
  json::object& from = const_cast<json::object&>(settings);
  if (from["type"].type() != json::value::TYPE_STRING) {
    return false;
  }
  const structs::string typeName = from["type"].unwrap<structs::string>();
  physics::body::body_type type;
  if (typeName == "static") {
    type = physics::body::STATIC;
  } else if (typeName == "kinematic") {
    type = physics::body::KINEMATIC;
  } else if (typeName == "dynamic") {
    type = physics::body::DYNAMIC;
  } else {
    return false;
  }
  float mass = 0.0f;
  if (type == physics::body::DYNAMIC) {
    mass = from["mass"].type() == json::value::TYPE_NUMBER
             ? (float)from["mass"].unwrap<double>()
             : 1.0f;
    mass = math::fmax(mass, 0.001f);
  }
  physics::world* world = world_of(obj);
  if (world == NULL) {
    return false;
  }

  const math::basis pose = obj->transform()->refresh_world();
  math::vec3 offset;
  physics::shape* shape = new_shape_of(obj, scale_of(pose), offset);
  if (shape == NULL) {
    return false;
  }
  physics::body* body =
    new physics::body(type, pose.pos(), pose.rot(), mass, NULL);
  body->addShape(shape, &offset);
  body->follows_object = true;
  body->object_position = pose.pos();
  body->object_rotation = pose.rot();
  PROPERTIES_DO_SILENT({ obj->set(body, true, true); });
  body->ctx = obj;
  obj->collider()->set_physEnt(body);
  if (obj->is_alive()) {
    world->addBody(body);
  }
  return true;
}

void
set_object_body_active(game_object* obj, bool active)
{
  physics::body* body = obj->phys_body().ref();
  if (body == NULL || !body->follows_object) {
    return;
  }
  if (!active) {
    if (body->world != NULL) {
      body->world->removeBody(body);
    }
    return;
  }
  physics::world* world = world_of(obj);
  if (body->world == NULL && world != NULL) {
    world->addBody(body);
  }
}

static bool
same_pose(const physics::body& body, const math::vec3& pos, const math::quat& rot)
{
  const math::quat& old = body.object_rotation;
  const float dot = old.x * rot.x + old.y * rot.y + old.z * rot.z + old.w * rot.w;
  return (pos - body.object_position).length2() < 1e-10f &&
         math::fabsf(dot) > 0.9999999f;
}

void
bodies_from_objects(physics::world& world, const float dt)
{
  for (int i = 0; i < world.bodies.size(); ++i) {
    physics::body* body = world.bodies[i];
    if (body == NULL || !body->follows_object || body->ctx == NULL ||
        body->ctx->transform().ref() == NULL) {
      continue;
    }
    const math::basis& pose = body->ctx->transform()->refresh_world();
    const math::vec3 pos = pose.pos();
    const math::quat rot = pose.rot();
    const bool kinematic = body->type == physics::body::KINEMATIC;
    if (same_pose(*body, pos, rot)) {
      if (kinematic) {
        body->velocity = math::vec3(0.0f);
      }
      continue;
    }
    if (kinematic && dt > 1e-5f) {
      // the step itself moves it there, so that it pushes what is in the way
      body->velocity = (pos - body->position) * (1.0f / dt);
    } else {
      body->position = pos;
    }
    body->quaternion = rot;
    body->object_position = pos;
    body->object_rotation = rot;
    body->aabbNeedsUpdate = true;
    body->wakeUp();
  }
}

void
objects_from_bodies(physics::world& world)
{
  for (int i = 0; i < world.bodies.size(); ++i) {
    physics::body* body = world.bodies[i];
    if (body == NULL || !body->follows_object || body->ctx == NULL ||
        body->type != physics::body::DYNAMIC ||
        body->sleepState == physics::body::ZZZ_SLEEPING ||
        body->ctx->transform().ref() == NULL) {
      continue;
    }
    game_object* obj = body->ctx;
    geom::transform* tr = obj->transform().ref();
    PROPERTIES_DO_SILENT(
      { tr->set_world_pose(body->position, body->quaternion); });
    const math::basis& pose = tr->refresh_world();
    body->object_position = pose.pos();
    body->object_rotation = pose.rot();
    obj->set_is_updated(true, true);
    if (obj->collider().ref() != NULL) {
      obj->collider()->update_collider(true);
    }
    if (obj->drawable_inst().ref() != NULL) {
      obj->drawable_inst()->update_basis();
    }
  }
}

} // namespace data
