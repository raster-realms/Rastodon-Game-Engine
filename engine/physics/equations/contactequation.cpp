// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./contactequation.h"

namespace physics {

  //Contact/non-penetration constraint equation
  contact_equation::contact_equation(body* abi, body* abj, const float amaxForce):
      equation(abi, abj, 0.0f, amaxForce)
    , si(NULL), sj(NULL)
    , restitution(0.0f)//"bounciness": u1 = -e*u0
  {}

  float contact_equation::computeB(float h)
  {
    static math::vec3 rixn, rjxn, penetrationVec;

    math::vec3& vi = bi->velocity;
    math::vec3& wi = bi->angularVelocity;
    math::vec3& fi = bi->force;
    math::vec3& taui = bi->torque;

    math::vec3& vj = bj->velocity;
    math::vec3& wj = bj->angularVelocity;
    math::vec3& fj = bj->force;
    math::vec3& tauj = bj->torque;

    jacobian_element& GA = jacobianElementA;
    jacobian_element& GB = jacobianElementB;

    math::vec3& n = ni;

    //calculate cross products
    rixn= ri.cross(n);
    rjxn= rj.cross(n);

    //g = xj+rj - (xi+ri)
    //G = [ -ni  -rixn  ni  rjxn ]
    GA.spatial= -n;
    GA.rotational= -rixn;
    GB.spatial= n;
    GB.rotational= rjxn;

    //calculate the penetration vector
    penetrationVec= bj->position+ rj - (bi->position+ ri);

    float g = n.dot(penetrationVec);

    //compute iteration
    float ePlusOne = restitution + 1.0;
    float GW = ePlusOne * vj.dot(n) - ePlusOne * vi.dot(n) + wj.dot(rjxn) - wi.dot(rixn);
    float GiMf = computeGiMf();

    return -g*a - GW*b - h*GiMf;
  }

  float contact_equation::getImpactVelocityAlongNormal()
  {
    static math::vec3 vi, vj, xi, xj, relVel;

    xi= bi->position + ri;
    xj= bj->position + rj;

    vi= bi->getVelocityAtWorldPoint(xi);
    vj= bj->getVelocityAtWorldPoint(xj);

    relVel= vi- vj;
    return ni.dot(relVel);
  }

  math::vec3 contact_equation::getImpactVelocityVec()
  {
    static math::vec3 vi, vj, xi, xj;

    xi = bi->position + ri;
    xj = bj->position + rj;

    vi = bi->getVelocityAtWorldPoint(xi);
    vj = bj->getVelocityAtWorldPoint(xj);

    return vi - vj;
  }

}