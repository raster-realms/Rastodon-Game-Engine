// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./springconstraint.h"

namespace physics {

spring_constraint::spring_constraint(body* a,
                                   body* b,
                                   const float restLength,
                                   const float stiffness,
                                   const float damping,
                                   const float relaxation)
  : distance_constraint(a, b, restLength, stiffness, relaxation)
  , springStiffness(stiffness)
  , springDamping(damping)
{
}

void
spring_constraint::update(const float dt)
{
  const float h = dt > 1e-6f ? dt : 1.0f / 60.0f;
  equation.bi = bodyA;
  equation.bj = bodyB;
  equation.distance = distance;
  equation.damping = springDamping;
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

  equation.setSpookParams(springStiffness, relaxation, h);
  wakeBodies();
}

void
spring_constraint::addEquations(solver* solver)
{
  distance_constraint::addEquations(solver);
}

void
spring_constraint::applyForces()
{
}

} // namespace physics
