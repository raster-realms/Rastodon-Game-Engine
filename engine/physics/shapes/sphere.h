// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_SHAPES_SPHERE_H_
#define ENGINE_PHYSICS_SHAPES_SPHERE_H_

#include "../../math.h"
#include "../../platf.h"

#include "./shape.h"

namespace physics {

class sphere : public shape
{
public:
  sphere(float radius);
  virtual ~sphere();

  float radius;

  virtual void updateBoundingSphereRadius();
  virtual void calculateLocalInertia(float mass, math::vec3& target);
  virtual float volume();
  virtual void calculateWorldAABB(const math::vec3& apos,
                                  const math::quat& aquat,
                                  math::vec3& min,
                                  math::vec3& max);
};

}

#endif
