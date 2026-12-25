#ifndef ENGINE_GAME_PICKING_H_
#define ENGINE_GAME_PICKING_H_

#include "../ext.h"
#include "../math.h"
#include "../structs/list.h"

namespace data {
class game_object;
}
namespace scene {
class scene;
}

// What is under a point of the screen: the scene is drawn once more, each
// object with its number for a colour, and read from there. For editors; without
// debug nothing is drawn and nothing is found.
//
// Points are in the window's pixels, from its upper left corner. A scene that is
// NULL is the active one.
namespace picking {

// the part of the window the scene is shown in, if not all of it
void
set_viewport(float x, float y, float w, float h);
void
clear_viewport();

// draws the scene for the functions below; before them, in each frame that asks
void
update(::scene::scene* scene);

// the object at a point or a little beside it, NULL if there is none
data::game_object*
object_at(::scene::scene* scene, float x, float y);
// adds those that can be seen in a rectangle, `most` at the most
void
objects_in_rect(::scene::scene* scene,
                float left,
                float top,
                float right,
                float bottom,
                structs::list<data::game_object*>& out,
                int most);
// where in the world the surface at a point is; false if there is none
bool
world_pos_at(float x, float y, math::vec3& pos);

}

#endif
