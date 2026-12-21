// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_CONSTRAINTS_SPRINGCONSTRAINT_H_
#define ENGINE_PHYSICS_CONSTRAINTS_SPRINGCONSTRAINT_H_

#include "./distanceconstraint.h"

namespace physics {

class spring_constraint : public distance_constraint
{
public:
  spring_constraint(body* a,
                   body* b,
                   const float restLength,
                   const float stiffness = 120.0f,
                   const float damping = 2.5f,
                   const float relaxation = 3.0f);

  virtual void update(const float dt);
  virtual void addEquations(solver* solver);
  virtual void applyForces();

  float springStiffness;
  float springDamping;
};

} // namespace physics

#endif
