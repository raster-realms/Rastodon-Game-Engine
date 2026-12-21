// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./distanceequation.h"

namespace physics {

distance_equation::distance_equation(body* abi,
                                 body* abj,
                                 const float aminForce,
                                 const float amaxForce)
  : contact_equation(abi, abj, amaxForce)
  , distance(0.0f)
  , damping(0.0f)
{
  minForce = aminForce;
}

float
distance_equation::computeB(float h)
{
  ASSERT(bi != NULL && bj != NULL);

  math::vec3& vi = bi->velocity;
  math::vec3& wi = bi->angularVelocity;
  math::vec3& vj = bj->velocity;
  math::vec3& wj = bj->angularVelocity;

  jacobian_element& GA = jacobianElementA;
  jacobian_element& GB = jacobianElementB;
  math::vec3& n = ni;

  math::vec3 penetrationVec = bj->position + rj - (bi->position + ri);
  const float plen = penetrationVec.length();
  if (plen > 1e-8f) {
    n = penetrationVec * (1.0f / plen);
  } else if (n.length2() < 1e-12f) {
    n = math::vec3(0.0f, 0.0f, 1.0f);
  }

  math::vec3 rixn = ri.cross(n);
  math::vec3 rjxn = rj.cross(n);

  GA.spatial = n * -1.0f;
  GA.rotational = rixn * -1.0f;
  GB.spatial = n;
  GB.rotational = rjxn;

  const float g = n.dot(penetrationVec) - distance;
  const float GW =
    vj.dot(n) - vi.dot(n) + wj.dot(rjxn) - wi.dot(rixn);
  const float GiMf = computeGiMf();
  return -g * a - GW * b * (1.0f + damping) - h * GiMf;
}

} // namespace physics
