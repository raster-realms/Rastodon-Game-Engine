#ifndef ENGINE_SCENE_CONTROLLER_H_
#define ENGINE_SCENE_CONTROLLER_H_

#include "../data/objects.h"
#include "../geom/collisions/colliders/collres.h"

namespace scene {

class controller : public data::component {
 public:
  controller(const structs::string& className);
  controller(const controller& oth);

  virtual void on_collision(const geom::collision_result& collres) {}

  virtual void before_update(const float dt) = 0;
  virtual void after_update(const float dt) = 0;

  mCLONEABLE_BASE(::scene::controller);

  // on_pre_collider_update,
  // on_pre_drawable

  // This class holds update function overrides fro the different game object
  // types.
  structs::string class_name;
};

}  // namespace scene

#endif