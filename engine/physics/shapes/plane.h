// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_SHAPES_PLANE_H_
#define ENGINE_PHYSICS_SHAPES_PLANE_H_

#include "../../math.h"
#include "../../platf.h"

#include "./shape.h"

namespace physics {

  //Base class for shapes
  class plane: public shape
  {
  public:
    plane();

    void computeWorldNormal(const math::quat& quat);

    virtual void updateBoundingSphereRadius();
    virtual void calculateLocalInertia(float mass, math::vec3& target);
    virtual float volume();
    virtual void calculateWorldAABB(
        const math::vec3& apos, const math::quat& aquat
      , math::vec3& min, math::vec3& max
    );

    //world oriented normal
    math::vec3 worldNormal;
    bool worldNormalNeedsUpdate;

  };

}
#endif