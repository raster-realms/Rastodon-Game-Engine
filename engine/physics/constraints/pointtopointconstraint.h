// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_CONSTRAINTS_POINTTOPOINTCONSTRAINT_H_
#define ENGINE_PHYSICS_CONSTRAINTS_POINTTOPOINTCONSTRAINT_H_

#include "../equations/pointtopointequation.h"
#include "./rigidconstraint.h"

namespace physics {

class point_to_point_constraint : public rigid_constraint
{
public:
  point_to_point_constraint(body* a,
                           body* b,
                           const float stiffness = 1e7f,
                           const float relaxation = 4.0f);

  virtual void update(const float dt);
  virtual void addEquations(solver* solver);

  point_to_point_equation eqX;
  point_to_point_equation eqY;
  point_to_point_equation eqZ;
  float stiffness;
  float relaxation;
};

} // namespace physics

#endif
