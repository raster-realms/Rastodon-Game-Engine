// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_CONSTRAINTS_RIGIDCONSTRAINT_H_
#define ENGINE_PHYSICS_CONSTRAINTS_RIGIDCONSTRAINT_H_

#include "../../math.h"
#include "../equations/equation.h"
#include "../objects/body.h"
#include "../solvers/solver.h"

namespace physics {

class world;

class rigid_constraint
{
public:
  rigid_constraint(body* a, body* b);
  virtual ~rigid_constraint();

  virtual void update(const float dt) = 0;
  virtual void addEquations(solver* solver) = 0;
  virtual void applyForces() {}

  void wakeBodies();

  world* world;
  body* bodyA;
  body* bodyB;
  math::vec3 pivotA;
  math::vec3 pivotB;
  bool collideConnected;

protected:
  math::vec3 worldAnchorA() const;
  math::vec3 worldAnchorB() const;
  math::vec3 worldOffsetA() const;
  math::vec3 worldOffsetB() const;
};

} // namespace physics

#endif
