// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./pointtopointconstraint.h"

namespace physics {

point_to_point_constraint::point_to_point_constraint(body* a,
                                                 body* b,
                                                 const float stiffness,
                                                 const float relaxation)
  : rigid_constraint(a, b)
  , eqX(a, b, 0, 1e6f)
  , eqY(a, b, 1, 1e6f)
  , eqZ(a, b, 2, 1e6f)
  , stiffness(stiffness)
  , relaxation(relaxation)
{
}

void
point_to_point_constraint::update(const float dt)
{
  const float h = dt > 1e-6f ? dt : 1.0f / 60.0f;
  const math::vec3 ra = worldOffsetA();
  const math::vec3 rb = worldOffsetB();

  eqX.bi = bodyA;
  eqX.bj = bodyB;
  eqX.ri = ra;
  eqX.rj = rb;
  eqX.setSpookParams(stiffness, relaxation, h);

  eqY.bi = bodyA;
  eqY.bj = bodyB;
  eqY.ri = ra;
  eqY.rj = rb;
  eqY.setSpookParams(stiffness, relaxation, h);

  eqZ.bi = bodyA;
  eqZ.bj = bodyB;
  eqZ.ri = ra;
  eqZ.rj = rb;
  eqZ.setSpookParams(stiffness, relaxation, h);

  wakeBodies();
}

void
point_to_point_constraint::addEquations(solver* solver)
{
  if (solver == NULL) {
    return;
  }
  solver->addEquation(&eqX);
  solver->addEquation(&eqY);
  solver->addEquation(&eqZ);
}

} // namespace physics
