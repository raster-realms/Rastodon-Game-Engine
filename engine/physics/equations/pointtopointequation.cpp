// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./pointtopointequation.h"

namespace physics {

point_to_point_equation::point_to_point_equation(body* abi,
                                           body* abj,
                                           const int aaxis,
                                           const float amaxForce)
  : equation(abi, abj, -amaxForce, amaxForce)
  , axis(aaxis)
  , ri(cVEC_ZERO)
  , rj(cVEC_ZERO)
{
}

float
point_to_point_equation::computeB(float h)
{
  ASSERT(bi != NULL && bj != NULL);
  ASSERT(axis >= 0 && axis <= 2);

  math::vec3& vi = bi->velocity;
  math::vec3& wi = bi->angularVelocity;
  math::vec3& vj = bj->velocity;
  math::vec3& wj = bj->angularVelocity;

  jacobian_element& GA = jacobianElementA;
  jacobian_element& GB = jacobianElementB;

  math::vec3 n(0.0f);
  n[axis] = 1.0f;

  math::vec3 rixn = ri.cross(n);
  math::vec3 rjxn = rj.cross(n);

  GA.spatial = n * -1.0f;
  GA.rotational = rixn * -1.0f;
  GB.spatial = n;
  GB.rotational = rjxn;

  math::vec3 penetration = bj->position + rj - (bi->position + ri);
  const float g = penetration[axis];
  const float GW =
    vj[axis] - vi[axis] + wj.dot(rjxn) - wi.dot(rixn);
  const float GiMf = computeGiMf();
  return -g * a - GW * b - h * GiMf;
}

} // namespace physics
