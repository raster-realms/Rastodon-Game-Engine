// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_SHAPES_SHAPE_H_
#define ENGINE_PHYSICS_SHAPES_SHAPE_H_

#include "../../dll.h"
#include "../../math.h"
#include "../../platf.h"

#include "../material/material.h"

#include "../utils/functions.h"

namespace physics {

  typedef void (*_vertex_callback)(math::vec3& vert);

  class body;

  class shape {
  public:

    enum shape_type {
        sphere= 0
      , plane= 1
      , BOX= 2
      , COMPOUND= 3
      , CONVEXPOLYHEDRON= 4
      , HEIGHTFIELD= 5
      , PARTICLE= 6
      , cylinder= 7
      , TRIMESH= 8
      , size= 9
    };

    static ENGINE_DATA _size idCounter;

    shape(shape_type atyp, material* amat= NULL);
    virtual ~shape();

    virtual void updateBoundingSphereRadius() =0;
    virtual void calculateLocalInertia(float mass, math::vec3& target) =0;
    virtual float volume() =0;

    virtual void calculateWorldAABB(
        const math::vec3& apos, const math::quat& aquat
      , math::vec3& min, math::vec3& max
    ) =0;

    _size id;
    shape_type type;

    material* material;
    body* body;

    float boundingSphereRadius;
    bool collisionResponse;
    int collisionFilterGroup, collisionFilterMask;
  };

}

#endif