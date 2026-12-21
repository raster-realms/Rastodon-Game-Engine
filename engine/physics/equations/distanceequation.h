// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_EQUATIONS_DISTANCEEQUATION_H_
#define ENGINE_PHYSICS_EQUATIONS_DISTANCEEQUATION_H_

#include "./contactequation.h"

namespace physics {

class distance_equation : public contact_equation
{
public:
  distance_equation(body* abi = NULL,
                   body* abj = NULL,
                   const float aminForce = -1e6f,
                   const float amaxForce = 1e6f);

  virtual float computeB(float h);

  float distance;
  float damping;
};

} // namespace physics

#endif
