// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_CONSTRAINTS_DISTANCECONSTRAINT_H_
#define ENGINE_PHYSICS_CONSTRAINTS_DISTANCECONSTRAINT_H_

#include "../equations/distanceequation.h"
#include "./rigidconstraint.h"

namespace physics {

class distance_constraint : public rigid_constraint
{
public:
  distance_constraint(body* a,
                     body* b,
                     const float dist,
                     const float stiffness = 1e7f,
                     const float relaxation = 4.0f);

  virtual void update(const float dt);
  virtual void addEquations(solver* solver);

  distance_equation equation;
  float distance;
  float stiffness;
  float relaxation;
};

} // namespace physics

#endif
