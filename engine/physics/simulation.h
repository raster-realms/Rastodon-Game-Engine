#ifndef ENGINE_PHYSICS_SIMULATION_H_
#define ENGINE_PHYSICS_SIMULATION_H_

#include "../ext.h"
#include "../math.h"

#include "./settings.h"
#include "./objects/body.h"

#include "./contacts.h"

#include "./world/world.h"


namespace scene {
  class scene;
}

#define MAX_GLOBAL_FRAME_CONTACTS 100

//namespace geom { class contact; }

namespace physics {

  //API
  void begin();
  void end(world& world);

  //should be called in conjunction with collision detection
  void pre_collisions(world& world);//before
  void update(world& world, const float dt);//after
  //void add_collision(geom::collider* ca, geom::collider* cb, physics::body* ba, physics::body* bb, const physics::contact& contact);//add contact
  void add_body(world& world, physics::body* body);
}

#endif