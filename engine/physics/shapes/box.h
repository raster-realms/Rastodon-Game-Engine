// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_SHAPES_BOX_H_
#define ENGINE_PHYSICS_SHAPES_BOX_H_

#include "../../math.h"
#include "../../platf.h"

#include "./shape.h"
#include "./convexpoly.h"

namespace physics {

  class box: public shape
  {
  public:

    static void calculateInertia(const math::vec3& halfExtents, const float mass, math::vec3& target);

    box(const math::vec3& hextend);
    virtual ~box();


    math::vec3 halfExtents;
    convex_polyhedron* convexPolyhedronRepresentation;

    void updateConvexPolyhedronRepresentation();
    virtual void updateBoundingSphereRadius();
    virtual void calculateLocalInertia(float mass, math::vec3& target);
    virtual float volume();

    void getSideNormals(math::vec3* sixTargetVectors, const math::quat* quat= NULL);
    
    void forEachWorldCorner(const math::vec3& pos, const math::quat& quat, _vertex_callback callb);
    virtual void calculateWorldAABB(
        const math::vec3& apos, const math::quat& aquat
      , math::vec3& min, math::vec3& max
    );

  };

}

#endif