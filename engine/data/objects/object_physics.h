#ifndef ENGINE_DATA_OBJECTS_OBJECT_PHYSICS_H_
#define ENGINE_DATA_OBJECTS_OBJECT_PHYSICS_H_

#include "../json/jsmnpp.h"

namespace physics {
class world;
}

namespace data {

class game_object;

// Gives the object a physics body in the shape of its collider, as "physbody"
// in an og file describes it: "type" is "static" (stands still), "kinematic"
// (moved by the game, pushes others) or "dynamic" (moved by the physics, with a
// "mass"). False if it has no collider, no scene or no such settings.
bool create_object_body(game_object* obj, const json::object& settings);

// The bodies made above and their objects move together. Before a physics step
// an object that the game has moved takes its body along, after the step the
// dynamic bodies take their objects along.
void bodies_from_objects(physics::world& world, const float dt);
void objects_from_bodies(physics::world& world);

// An object that is switched off has its body out of the world.
void set_object_body_active(game_object* obj, bool active);

} // namespace data

#endif
