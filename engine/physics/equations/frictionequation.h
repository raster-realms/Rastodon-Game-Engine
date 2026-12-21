// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_EQUATIONS_FRICTIONEQUATION_H_
#define ENGINE_PHYSICS_EQUATIONS_FRICTIONEQUATION_H_

#include "./equation.h"

namespace physics {

  class friction_equation: public equation
  {
  public:
    friction_equation(body* abi= NULL, body* abj = NULL, const float slipForce= 0.0f);

    virtual float computeB(float h);

    float restitution;
    math::vec3 ri, rj;
    math::vec3 t;//tangent
    bool torsional;
  };

}
#endif