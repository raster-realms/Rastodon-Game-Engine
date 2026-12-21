// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_EQUATIONS_CONTACTEQUATION_H_
#define ENGINE_PHYSICS_EQUATIONS_CONTACTEQUATION_H_

#include "./equation.h"
#include "../shapes/shape.h"

namespace physics {

  class contact_equation: public equation
  {
  public:
    contact_equation(body* abi= NULL, body* abj = NULL, const float amaxForce= 1e6);

    virtual float computeB(float h);
    float getImpactVelocityAlongNormal();
    math::vec3 getImpactVelocityVec();

    float restitution;
    math::vec3 ri, rj;
    math::vec3 ni;

    physics::shape *si, *sj;
  };

}
#endif