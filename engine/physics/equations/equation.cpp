// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./equation.h"

namespace physics {

  _size equation::idCounter = 0;

  equation::equation(body* abi, body* abj, const float aminForce, const float amaxForce):
      id(equation::idCounter++)
    , bi(abi)
    , bj(abj)
    , minForce(aminForce)
    , maxForce(amaxForce)
    , a(0.0f)
    , b(0.0f)
    , eps(0.0f)
    , enabled(true)
    , multiplier(0.0f)
  {

    //ASSERT(bi != NULL && bj != NULL);
    setSpookParams(1e7, 4.0f, 1.0f/60.0f);
  }

  //Computes G*W, where W are the body velocities
  float equation::computeGW()
  {
    jacobian_element &GA = jacobianElementA, &GB = jacobianElementB;
    ASSERT(bi != NULL && bj != NULL);
    math::vec3 &vi = bi->velocity, &vj = bj->velocity;
    math::vec3 &wi = bi->angularVelocity, &wj = bj->angularVelocity;
    return GA.multiplyVectors(vi, wi) + GB.multiplyVectors(vj, wj);
  }

  //Computes G*q, where q are the generalized body coordinates
  float equation::computeGq()
  {
    jacobian_element &GA = jacobianElementA, &GB = jacobianElementB;
    ASSERT(bi != NULL && bj != NULL);
    math::vec3 &xi = bi->position, &xj = bj->position;
    return GA.spatial.dot(xi) + GB.spatial.dot(xj);
  }

  //Computes G*inv(M)*f, where M is the mass matrix with diagonal blocks for each body, and f are the forces on the bodies.
  float equation::computeGiMf()
  {
    static math::vec3 iMfi, iMfj;
    static math::vec3 invIi_vmult_taui, invIj_vmult_tauj;

    jacobian_element &GA = jacobianElementA, &GB = jacobianElementB;
    ASSERT(bi != NULL && bj != NULL);
  
    math::vec3 &fi = bi->force, &ti = bi->torque;
    math::vec3 &fj = bj->force, &tj = bj->torque;

    float invMassi = bi->invMassSolve;
    float invMassj = bj->invMassSolve;

    iMfi= fi*invMassi;
    iMfj= fj*invMassj;

    invIi_vmult_taui= bi->invInertiaWorldSolve*ti;
    invIj_vmult_tauj= bj->invInertiaWorldSolve*tj;

    return GA.multiplyVectors(iMfi, invIi_vmult_taui) + GB.multiplyVectors(iMfj, invIj_vmult_tauj);
  }

  //Computes the RHS of the SPOOK equation
  float equation::computeB(float ka, float kb, float h)
  {
    float GW= computeGW(), Gq= computeGq(), GiMf= computeGiMf();
    return - Gq * ka - GW * kb - GiMf*h;
  }
  float equation::computeB(float h)
  {
    return computeB(a, b, h);
  }

  //Computes G*Wlambda, where W are the body
  float equation::computeGWlambda()
  {
    jacobian_element &GA = jacobianElementA, &GB = jacobianElementB;
    ASSERT(bi != NULL && bj != NULL);
    math::vec3 &vi = bi->vlambda, &vj = bj->vlambda;
    math::vec3 &wi = bi->wlambda, &wj = bj->wlambda;
    return GA.multiplyVectors(vi,wi) + GB.multiplyVectors(vj,wj);
  }

  //Computes G*inv(M)*G'
  float equation::computeGiMGt()
  {
    static math::vec3 tmp;

    jacobian_element &GA = jacobianElementA, &GB = jacobianElementB;

    float invMassi = bi->invMassSolve;
    float invMassj = bj->invMassSolve;
    math::mat3 invIi = bi->invInertiaWorldSolve;
    math::mat3 invIj = bj->invInertiaWorldSolve;
    float result = invMassi + invMassj;

    tmp= invIi*GA.rotational;
    result += tmp.dot(GA.rotational);

    tmp= invIj*GB.rotational;
    result += tmp.dot(GB.rotational);

    return  result;
  }

  /*
  static math::vec3
      addToWlambda_temp
    , addToWlambda_Gi
    , addToWlambda_Gj
    , addToWlambda_ri
    , addToWlambda_rj
    , addToWlambda_Mdiag;
  */

  //Add constraint velocity to the bodies
  void equation::addToWlambda(const float deltalambda)
  {
    jacobian_element &GA = jacobianElementA, &GB = jacobianElementB;
    static math::vec3 temp;// = addToWlambda_temp; !!! double check

    //Add to linear velocity
    //v_lambda += inv(M) * delta_lamba * G
    bi->vlambda= bi->vlambda + GA.spatial*(bi->invMassSolve * deltalambda);
    bj->vlambda= bj->vlambda + GB.spatial*(bj->invMassSolve * deltalambda);

    //Add to angular velocity
    temp= bi->invInertiaWorldSolve*GA.rotational;
    bi->wlambda= bi->wlambda + temp*deltalambda;

    temp= bj->invInertiaWorldSolve*GB.rotational;
    bj->wlambda = bj->wlambda + temp*deltalambda;
  }

  //Compute the denominator part of the SPOOK equation: C = G*inv(M)*G' + eps
  float equation::computeC() { return computeGiMGt() + eps; }

}