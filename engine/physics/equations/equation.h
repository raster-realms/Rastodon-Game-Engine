// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_EQUATIONS_EQUATION_H_
#define ENGINE_PHYSICS_EQUATIONS_EQUATION_H_

#include "../../dll.h"
#include "../../math.h"
#include "../objects/body.h"

namespace physics {

  class jacobian_element {
  public:
    inline float multiplyElement(const jacobian_element& element) {
      return element.spatial.dot(spatial) + element.rotational.dot(rotational);
    }

    inline float multiplyVectors(const math::vec3& spat, const math::vec3& rotat) {
      return spat.dot(this->spatial) + rotat.dot(this->rotational);
    }

    math::vec3 spatial, rotational;
  };

  class equation {
  public:
    static ENGINE_DATA _size idCounter;

    equation(body* abi= NULL, body* abj=NULL, const float aminForce= -1e6, const float amaxForce= 1e6);

    inline void setSpookParams(const float stiffness, const float relaxation, const float timeStep) {
      float d = relaxation, k = stiffness, h = timeStep;
      a = 4.0f/(h*(1.0f+4.0f*d));
      b = (4.0f*d)/(1.0f+4.0f*d);
      eps = 4.0f/(h*h*k*(1.0f+ 4.0f*d));
    }

    float computeGW();
    float computeGq();
    float computeB(float ka, float kb, float h);
    virtual float computeB(float h);

    float computeGWlambda();
    float computeGiMf();

    float computeGiMGt();
    void addToWlambda(const float deltalambda);
    float computeC();

    _size id;
    body *bi, *bj;
    float minForce, maxForce;
    float a, b, eps;
    jacobian_element jacobianElementA, jacobianElementB;
    bool enabled;
    float multiplier;
  };

}
#endif