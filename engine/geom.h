#ifndef ENGINE_GEOM_H_
#define ENGINE_GEOM_H_

// collisions
#include "./geom/collisions/aabbtree.h"
#include "./geom/collisions/colliders/collider.h"
#include "./geom/collisions/colliders/collres.h"
#include "./geom/collisions/colliders/mesh_collider.h"
#include "./geom/collisions/contact.h"
#include "./geom/collisions/raycastres.h"

// gjk
#include "./geom/collisions/colliders/gjk/gjk.h"

// primitives
#include "./geom/capsule.h"
#include "./geom/cylinder.h"
#include "./geom/plane.h"
#include "./geom/prim/triangle.h"
#include "./geom/ray.h"
#include "./geom/sphere.h"


// boxes
#include "./geom/boxes/aabb.h"
#include "./geom/boxes/abox.h"
#include "./geom/boxes/obb.h"

// frustrum
#include "./geom/collisions/arbiter/arbiter.h"
#include "./geom/frustrum.h"


// paths

#endif