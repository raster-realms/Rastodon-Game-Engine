// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./distanceconstraint.h"

namespace physics {

distance_constraint::distance_constraint(body* a,
                                       body* b,
                                       const float dist,
                                       const float stiffness,
                                       const float relaxation)
  : rigid_constraint(a, b)
  , equation(a, b, -1e6f, 1e6f)
  , distance(dist)
  , stiffness(stiffness)
  , relaxation(relaxation)
{
  equation.distance = distance;
}

void
distance_constraint::update(const float dt)
{
  const float h = dt > 1e-6f ? dt : 1.0f / 60.0f;
  equation.bi = bodyA;
  equation.bj = bodyB;
  equation.distance = distance;
  equation.damping = 0.0f;
  equation.ri = worldOffsetA();
  equation.rj = worldOffsetB();

  math::vec3 penetration =
    bodyB->position + equation.rj - (bodyA->position + equation.ri);
  const float plen = penetration.length();
  if (plen > 1e-8f) {
    equation.ni = penetration * (1.0f / plen);
  } else {
    equation.ni = math::vec3(0.0f, 0.0f, 1.0f);
  }

  equation.setSpookParams(stiffness, relaxation, h);
  wakeBodies();
}

void
distance_constraint::addEquations(solver* solver)
{
  if (solver == NULL) {
    return;
  }
  solver->addEquation(&equation);
}

} // namespace physics
