// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_EQUATIONS_POINTTOPOINTEQUATION_H_
#define ENGINE_PHYSICS_EQUATIONS_POINTTOPOINTEQUATION_H_

#include "./equation.h"

namespace physics {

class point_to_point_equation : public equation
{
public:
  point_to_point_equation(body* abi = NULL,
                       body* abj = NULL,
                       const int aaxis = 0,
                       const float amaxForce = 1e6f);

  virtual float computeB(float h);

  int axis;
  math::vec3 ri;
  math::vec3 rj;
};

} // namespace physics

#endif
