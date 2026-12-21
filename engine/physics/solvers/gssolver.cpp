// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./gssolver.h"

#include "../world/world.h"

namespace physics {

gs_solver::gs_solver()
  : solver()
{
}

_size
gs_solver::solve(const float dt, physics::world* world)
{
  static float* invCs = NULL;
  static float* Bs = NULL;
  static float* lambda = NULL;
  static _size eqCap = 0;
  static _size* bodyStamp = NULL;
  static _size bodyStampCap = 0;
  static _size stampGen = 1;

  _size iter = 0;
  _size maxIter = iterations;
  float tolSquared = tolerance * tolerance;
  _size Neq = equations.size();
  structs::list<physics::body*>& bodies = world->bodies;
  _size Nbodies = bodies.size();
  float h = dt;
  float B = 0.0f;
  float invC = 0.0f;
  float deltalambda = 0.0f;
  float deltalambdaTot = 0.0f;
  float GWlambda = 0.0f;
  float lambdaj = 0.0f;

  if (Neq == 0) {
    return 0;
  }

  if (Neq > eqCap) {
    eqCap = Neq + 64;
    delete[] invCs;
    delete[] Bs;
    delete[] lambda;
    invCs = new float[eqCap];
    Bs = new float[eqCap];
    lambda = new float[eqCap];
  }

  if (Nbodies > bodyStampCap) {
    bodyStampCap = Nbodies + 64;
    delete[] bodyStamp;
    bodyStamp = new _size[bodyStampCap];
    platf::memset(bodyStamp, 0, bodyStampCap * sizeof(_size));
    stampGen = 1;
  }

  stampGen++;
  if (stampGen == 0) {
    platf::memset(bodyStamp, 0, bodyStampCap * sizeof(_size));
    stampGen = 1;
  }

  for (int i = 0; i < Neq; i++) {
    equation* c = equations[i];
    body* bi = c->bi;
    body* bj = c->bj;
    if (bi != NULL && bi->worldIndex < Nbodies &&
        bodies[bi->worldIndex] == bi) {
      bodyStamp[bi->worldIndex] = stampGen;
    }
    if (bj != NULL && bj->worldIndex < Nbodies &&
        bodies[bj->worldIndex] == bj) {
      bodyStamp[bj->worldIndex] = stampGen;
    }
  }

  for (_size i = 0; i < Nbodies; i++) {
    if (bodyStamp[i] != stampGen) {
      continue;
    }
    bodies[i]->updateSolveMassProperties();
  }

  for (int i = 0; i < Neq; i++) {
    equation* c = equations[i];
    lambda[i] = 0.0f;
    Bs[i] = c->computeB(h);
    invCs[i] = 1.0f / c->computeC();
  }

  for (_size i = 0; i < Nbodies; i++) {
    if (bodyStamp[i] != stampGen) {
      continue;
    }
    body* b = bodies[i];
    math::vec3& vlambda = b->vlambda;
    math::vec3& wlambda = b->wlambda;
    vlambda = cVEC_ZERO;
    wlambda = cVEC_ZERO;
  }

  for (iter = 0; iter < maxIter; iter++) {
    deltalambdaTot = 0.0f;

    for (int j = 0; j < Neq; j++) {
      equation* c = equations[j];

      B = Bs[j];
      invC = invCs[j];
      lambdaj = lambda[j];
      GWlambda = c->computeGWlambda();
      deltalambda = invC * (B - GWlambda - c->eps * lambdaj);

      if (lambdaj + deltalambda < c->minForce) {
        deltalambda = c->minForce - lambdaj;
      } else if (lambdaj + deltalambda > c->maxForce) {
        deltalambda = c->maxForce - lambdaj;
      }
      lambda[j] += deltalambda;

      deltalambdaTot += deltalambda > 0.0f ? deltalambda : -deltalambda;

      c->addToWlambda(deltalambda);
    }

    if (deltalambdaTot * deltalambdaTot < tolSquared) {
      break;
    }
  }

  for (_size i = 0; i < Nbodies; i++) {
    if (bodyStamp[i] != stampGen) {
      continue;
    }
    body* b = bodies[i];
    math::vec3& v = b->velocity;
    math::vec3& w = b->angularVelocity;

    b->vlambda = b->linearFactor * b->vlambda;
    v = v + b->vlambda;

    b->wlambda = b->angularFactor * b->wlambda;
    w = w + b->wlambda;
  }

  float invDt = 1.0f / h;
  for (int j = 0; j < Neq; j++) {
    equations[j]->multiplier = lambda[j] * invDt;
  }

  return iter;
}

}
