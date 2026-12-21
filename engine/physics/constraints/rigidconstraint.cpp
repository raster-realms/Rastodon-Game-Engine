// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./rigidconstraint.h"

#include "../world/world.h"

namespace physics {

rigid_constraint::rigid_constraint(body* a, body* b)
  : world(NULL)
  , bodyA(a)
  , bodyB(b)
  , pivotA(cVEC_ZERO)
  , pivotB(cVEC_ZERO)
  , collideConnected(true)
{
}

rigid_constraint::~rigid_constraint() {}

void
rigid_constraint::wakeBodies()
{
  if (bodyA != NULL && bodyA->sleepState == body::ZZZ_SLEEPING) {
    bodyA->wakeUp();
  }
  if (bodyB != NULL && bodyB->sleepState == body::ZZZ_SLEEPING) {
    bodyB->wakeUp();
  }
}

math::vec3
rigid_constraint::worldAnchorA() const
{
  if (bodyA == NULL) {
    return cVEC_ZERO;
  }
  return bodyA->pointToWorldFrame(pivotA);
}

math::vec3
rigid_constraint::worldAnchorB() const
{
  if (bodyB == NULL) {
    return cVEC_ZERO;
  }
  return bodyB->pointToWorldFrame(pivotB);
}

math::vec3
rigid_constraint::worldOffsetA() const
{
  if (bodyA == NULL) {
    return cVEC_ZERO;
  }
  return worldAnchorA() - bodyA->position;
}

math::vec3
rigid_constraint::worldOffsetB() const
{
  if (bodyB == NULL) {
    return cVEC_ZERO;
  }
  return worldAnchorB() - bodyB->position;
}

} // namespace physics
