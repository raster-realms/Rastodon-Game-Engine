// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./frictionequation.h"

namespace physics {

  //Constrains the slipping in a contact along a tangent
  friction_equation::friction_equation(body* abi, body* abj, const float slipForce):
      equation(abi, abj, -slipForce, slipForce)
    , restitution(0.0)
    , t(cVEC_ZERO)
    , torsional(false)
  {}

  float friction_equation::computeB(float h)
  {
    jacobian_element& GA = jacobianElementA;
    jacobian_element& GB = jacobianElementB;

    if (torsional) {
      GA.spatial = cVEC_ZERO;
      GA.rotational = -t;
      GB.spatial = cVEC_ZERO;
      GB.rotational = t;
    } else {
      math::vec3 rixt, rjxt;
      rixt= ri.cross(t);
      rjxt= rj.cross(t);

      //G = [-t -rixt t rjxt]
      //and remember, this is a pure velocity constraint, g is always zero!
      GA.spatial= -t;
      GA.rotational= -rixt;
      GB.spatial= t;
      GB.rotational= rjxt;
    }

    float GW = computeGW();
    float GiMf = computeGiMf();

    return -GW*b - h*GiMf;
  }

}