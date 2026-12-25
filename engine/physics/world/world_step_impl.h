// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "../clock.h"
#include "./world.h"

#include "../constraints/rigidconstraint.h"
#include "../settings.h"

namespace physics {

static bool
constraintBodiesAtRest(rigid_constraint* jc)
{
  if (jc == NULL) {
    return true;
  }
  body* ba = jc->bodyA;
  body* bb = jc->bodyB;
  const auto sleepingDynamic = [](body* body) {
    return body != NULL && body->type == body::DYNAMIC && body->allowSleep &&
           body->sleepState == body::ZZZ_SLEEPING;
  };
  return sleepingDynamic(ba) && sleepingDynamic(bb);
}

static void
collect_world_entity_stats(world* world)
{
  world->stepStats.bodiesTotal = world->bodies.size();
  world->stepStats.bodiesDynamic = 0;
  world->stepStats.bodiesAsleep = 0;

  const _size n = world->bodies.size();
  for (_size i = 0; i < n; ++i) {
    body* body = world->bodies[i];
    if (body == NULL) {
      continue;
    }
    if (body->type == body::DYNAMIC) {
      world->stepStats.bodiesDynamic++;
    }
    if (body->sleepState == body::ZZZ_SLEEPING) {
      world->stepStats.bodiesAsleep++;
    }
  }

  world->stepStats.jointsTotal = world->constraints.size();
  world->stepStats.jointsAsleep = 0;
  const _size nj = world->constraints.size();
  for (_size i = 0; i < nj; ++i) {
    rigid_constraint* jc = world->constraints[i];
    if (constraintBodiesAtRest(jc)) {
      world->stepStats.jointsAsleep++;
    }
  }
}

static _size
computeAdaptiveSubsteps(world* world, const float dt, const _size maxSubSteps)
{
  (void)world;
  (void)dt;
  (void)maxSubSteps;
  return 1;
}

// TODO: Double check the step method. Why aren't we nullifying the eqaution
// containers on each frame?
void
world::step(const float dt, const float tpassed, const _size maxSubSteps)
{
  (void)tpassed;
  const _size substeps = computeAdaptiveSubsteps(this, dt, maxSubSteps);
  const float h = dt / (float)substeps;
  for (_size s = 0; s < substeps; ++s) {
    internalStep(h);
  }
}

void
world::generateContacts()
{
  contacts.clear();
  frictionEquations.clear();
  if (narrowphase == NULL) {
    return;
  }

  narrowphase->currentContactMaterial = &defaultContactMaterial;
  narrowphase->result = &contacts;
  narrowphase->frictionResult = &frictionEquations;

  const _size n = bodies.size();
  static const _size kMaxSkipBodies = kBroadphaseMaxBodies;
  static bool skipConnected[kMaxSkipBodies][kMaxSkipBodies];
  if (n > kMaxSkipBodies) {
    platf::memset(skipConnected, 0, sizeof(skipConnected));
  } else {
    // rows are kMaxSkipBodies wide: clear the first n of each of n rows
    for (_size r = 0; r < n; ++r) {
      platf::memset(skipConnected[r], 0, n * sizeof(bool));
    }
  }

  const _size nconstraints = constraints.size();
  for (_size ci = 0; ci < nconstraints; ++ci) {
    rigid_constraint* jc = constraints[ci];
    if (jc == NULL || jc->collideConnected) {
      continue;
    }
    body* ba = jc->bodyA;
    body* bb = jc->bodyB;
    if (ba == NULL || bb == NULL) {
      continue;
    }
    _size ia = n;
    _size ib = n;
    for (_size k = 0; k < n; ++k) {
      if (bodies[k] == ba) {
        ia = k;
      }
      if (bodies[k] == bb) {
        ib = k;
      }
    }
    if (ia < kMaxSkipBodies && ib < kMaxSkipBodies) {
      skipConnected[ia][ib] = true;
      skipConnected[ib][ia] = true;
    }
  }

  for (_size i = 0; i < n; ++i) {
    body* body = bodies[i];
    if (body == NULL || body->type == body::GHOST || !body->collisionResponse) {
      continue;
    }
    // (what stands still keeps its box: bodies_from_objects tells when it was moved)
    if (body->type != body::STATIC || !body->follows_object || body->aabbNeedsUpdate) {
      body->updateAABB();
    }
  }

  auto tryPair = [&](const _size ia, const _size ib) {
    _size i = ia;
    _size j = ib;
    if (i == j) {
      return;
    }
    if (i > j) {
      const _size tmp = i;
      i = j;
      j = tmp;
    }

    stepStats.bodyPairsTested++;

    body* bi = bodies[i];
    body* bj = bodies[j];
    if (bi == NULL || bj == NULL || bi->type == body::GHOST || bj->type == body::GHOST ||
        !bi->collisionResponse || !bj->collisionResponse) {
      stepStats.bodyPairsFiltered++;
      return;
    }
    if (bi->type == body::STATIC && bj->type == body::STATIC) {
      stepStats.bodyPairsFiltered++;
      return;
    }
    if (bi->type == body::DYNAMIC && bj->type == body::DYNAMIC &&
        bi->sleepState == body::ZZZ_SLEEPING &&
        bj->sleepState == body::ZZZ_SLEEPING) {
      stepStats.bodyPairsFiltered++;
      return;
    }
    if (i < kMaxSkipBodies && j < kMaxSkipBodies && skipConnected[i][j]) {
      stepStats.bodyPairsFiltered++;
      return;
    }
    if (!((bi->collisionFilterMask & bj->collisionFilterGroup) &&
          (bj->collisionFilterMask & bi->collisionFilterGroup))) {
      stepStats.bodyPairsFiltered++;
      return;
    }
    if (!bi->aabb.overlaps(bj->aabb)) {
      stepStats.bodyPairsFiltered++;
      return;
    }

    const _size ncontactsBefore = contacts.size();
    const _size nfrictionBefore = frictionEquations.size();
    this->narrowphase->getContacts(bi, bj, this, &contacts, &frictionEquations, NULL);
    if (contacts.size() > ncontactsBefore ||
        frictionEquations.size() > nfrictionBefore) {
      stepStats.bodyPairsWithContacts++;
    }
  };

  // static pairs never collide, so only bodies that move get paired: each
  // with every other body, a moving pair once (from its lower index). With a
  // few cars among many static props this is cars x bodies, not bodies^2.
  structs::list<_size> moving(n > 0 ? n : 1);
  for (_size i = 0; i < n; ++i) {
    body* bi = bodies[i];
    if (bi != NULL && bodyEligibleForBroadphase(bi) && bi->type != body::STATIC) {
      moving.push_back(i);
    }
  }
  structs::list<bool> isMoving;
  isMoving.resize(n, false);
  for (_size m = 0; m < moving.size(); ++m) {
    isMoving[moving[m]] = true;
  }
  for (_size m = 0; m < moving.size(); ++m) {
    const _size i = moving[m];
    for (_size j = 0; j < n; ++j) {
      if (j == i || (isMoving[j] && j < i)) {
        continue;
      }
      tryPair(i, j);
    }
  }
}

void
world::internalStep(const float dt)
{
  last_dt = dt;
  // World_step_preStepEvent = {type:"preStep"},
  // World_step_collideEvent = {type:body.COLLIDE_EVENT_NAME, body:null,
  // contact:null },

  // World_step_oldContacts = [], // Pools for unused objects
  // World_step_frictionEquationPool = [],

  // World_step_p1 = [], // Reusable arrays for collision pairs
  // World_step_p2 = [],

  // Temporary vectors and quats
  math::vec3 World_step_gvec = cVEC_ZERO, World_step_vi = cVEC_ZERO,
             World_step_vj = cVEC_ZERO;
  math::vec3 World_step_wi = cVEC_ZERO, World_step_wj = cVEC_ZERO;

  math::vec3 World_step_t1 = cVEC_ZERO, World_step_t2 = cVEC_ZERO;
  math::vec3 World_step_rixn = cVEC_ZERO, World_step_rjxn = cVEC_ZERO;
  math::vec3 invI_tau_dt = cVEC_ZERO;

  math::quat World_step_step_q, World_step_step_w, World_step_step_wq;

  // Add gravity to all objects
  _size N = bodies.size();
  for (_size i = 0; i < N; i++) {
    body* bi = bodies[i];
    math::vec3& f = bi->force;
    float& m = bi->mass;
    if (bi->type == body::DYNAMIC) {
      f.x += m * gravity.x; // gx;
      f.y += m * gravity.y; // gy;
      f.z += m * gravity.z; // gz;
    }
    // int a = 3;
  }

  collect_world_entity_stats(this);
  stepStats.bodyPairsTested = 0;
  stepStats.bodyPairsFiltered = 0;
  stepStats.bodyPairsWithContacts = 0;
  stepStats.solverIslands = 0;

  generateContacts();

  stepStats.contactEquations = contacts.size();
  stepStats.frictionEquations = frictionEquations.size();
  stepStats.frictionTorsional = 0;
  for (_size fi = 0; fi < frictionEquations.size(); ++fi) {
    if (frictionEquations[fi].torsional) {
      stepStats.frictionTorsional++;
    }
  }

  // Add all friction eqs
  for (_size fri = 0; fri < frictionEquations.size(); fri++) {
    solver->addEquation(&frictionEquations[fri]);
  }

  _size ncontacts = contacts.size();
  for (_size k = 0; k < ncontacts; k++) {
    // Current contact
    contact_equation& c = contacts[k];

    // Get current collision indeces
    body *bi = c.bi, *bj = c.bj;
    shape *si = c.si, *sj = c.sj;

    // Get collision properties
    contact_material* cm;
    if (bi->material && bj->material) {
      cm = getContactMaterial(bi->material, bj->material);
      if (cm == NULL)
        cm = &defaultContactMaterial;
    } else {
      cm = &defaultContactMaterial;
    }

    // c.enabled = bi.collisionResponse && bj.collisionResponse &&
    // si.collisionResponse && sj.collisionResponse;

    float mu = cm->friction;
    // c.restitution = cm.restitution;

    // If friction or restitution were specified in the material, use them
    if (bi->material && bj->material) {
      if (bi->material->friction > 0.0f && bj->material->friction > 0.0f) {
        mu = bi->material->friction * bj->material->friction;
      }

      if (bi->material->restitution > 0.0f &&
          bj->material->restitution > 0.0f) {
        c.restitution = bi->material->restitution * bj->material->restitution;
      }
    }

    solver->addEquation(&c);

    if (bi->allowSleep && bi->type == body::DYNAMIC &&
        bi->sleepState == body::ZZZ_SLEEPING &&
        bj->type == body::DYNAMIC && bj->sleepState == body::ZZZ_AWAKE) {
      bi->_wakeUpAfterNarrowphase = true;
    }

    if (bj->allowSleep && bj->type == body::DYNAMIC &&
        bj->sleepState == body::ZZZ_SLEEPING &&
        bi->type == body::DYNAMIC && bi->sleepState == body::ZZZ_AWAKE) {
      bj->_wakeUpAfterNarrowphase = true;
    }

    if (bi->allowSleep && bi->type == body::DYNAMIC &&
        bi->sleepState == body::ZZZ_SLEEPING &&
        bj->sleepState == body::ZZZ_AWAKE && bj->type != body::STATIC) {
      float speedSquaredB =
        bj->velocity.length2() + bj->angularVelocity.length2();
      float speedLimitSquaredB = math::powf(bj->sleepSpeedLimit, 2.0f);
      if (speedSquaredB >= speedLimitSquaredB * 2.0f) {
        bi->_wakeUpAfterNarrowphase = true;
      }
    }

    if (bj->allowSleep && bj->type == body::DYNAMIC &&
        bj->sleepState == body::ZZZ_SLEEPING &&
        bi->sleepState == body::ZZZ_AWAKE && bi->type != body::STATIC) {
      float speedSquaredA =
        bi->velocity.length2() + bi->angularVelocity.length2();
      float speedLimitSquaredA = math::powf(bi->sleepSpeedLimit, 2.0f);
      if (speedSquaredA >= speedLimitSquaredA * 2.0f) {
        bj->_wakeUpAfterNarrowphase = true;
      }
    }

    /*
    // Now we know that i and j are in contact. Set collision matrix state
    this.collisionMatrix.set(bi, bj, true);

    if (!this.collisionMatrixPrevious.get(bi, bj)) {
      // First contact!
      // We reuse the collideEvent object, otherwise we will end up creating new
    objects for each new contact, even if there's no event listener attached.
      World_step_collideEvent.body = bj;
      World_step_collideEvent.contact = c;
      bi.dispatchEvent(World_step_collideEvent);

      World_step_collideEvent.body = bi;
      bj.dispatchEvent(World_step_collideEvent);
    }

    this.bodyOverlapKeeper.set(bi.id, bj.id);
    this.shapeOverlapKeeper.set(si.id, sj.id);*/
  }

  // Wake up bodies
  for (_size i = 0; i < N; i++) {
    body* bi = bodies[i];
    if (bi->_wakeUpAfterNarrowphase) {
      bi->wakeUp();
      bi->_wakeUpAfterNarrowphase = false;
    }
  }

  // Add user-added constraints
  const _size Nconstraints = constraints.size();
  for (_size i = 0; i < Nconstraints; i++) {
    rigid_constraint* c = constraints[i];
    if (c == NULL || constraintBodiesAtRest(c)) {
      continue;
    }
    c->update(dt);
    c->addEquations(solver);
  }

  // Solve the constrained system
  stepStats.solverEquations = solver->numEq();
  stepStats.solverIterationLimit = solver->iterations;
  stepStats.solverIterations = solver->solve(dt, this);
  const _size touchEq =
    stepStats.contactEquations + stepStats.frictionEquations;
  stepStats.jointEquations =
    stepStats.solverEquations > touchEq ? stepStats.solverEquations - touchEq : 0;

  // Remove all contacts from solver
  solver->removeAllEquations();

  // mLOG(platf::log_type::SUCCESS, "%d", contacts.size()+
  // frictionEquations.size());

  if (contacts.size() + frictionEquations.size() > 4) {
    // physics::settings.paused = true;
  }

  contacts.clear();
  frictionEquations.clear();

  // Apply damping, see http://code.google.com/p/bullet/issues/detail?id=74 for
  // details var pow = Math.pow;
  for (_size i = 0; i < N; i++) {
    body* bi = bodies[i];
    if (bi->type == body::DYNAMIC) // Only for dynamic bodies
    {
      float ld = math::powf(1.0 - bi->linearDamping, dt);
      math::vec3& v = bi->velocity;
      v = v * ld;
      math::vec3& av = bi->angularVelocity;
      // TODO: Double heck why there was a check if the av is not falselike
      float ad = math::powf(1.0 - bi->angularDamping, dt);
      av = av * ad;
    }
  }

  //_size stepnumber= stepnumber;
  bool quatNormalize = stepnumber % (quatNormalizeSkip + 1) == 0;
  // bool quatNormalizeFast = quatNormalizeFast;

  for (_size i = 0; i < N; i++) {
    // if (bodies[i]->type == body::body_type::STATIC) continue;
    bodies[i]->integrate(dt, quatNormalize, quatNormalizeFast);
  }

  for (_size i = 0; i < N; i++) {
    body* b = bodies[i];
    b->force = cVEC_ZERO;
    b->torque = cVEC_ZERO;
  }

  // Update world time
  time += dt;
  stepnumber += 1;

  // Invoke post-step callbacks
  /*for(i=0; i!==N; i++){
    var bi = bodies[i];
    var postStep = bi.postStep;
    if(postStep){
      postStep.call(bi);
    }
  }
  */

  // Sleeping update
  if (allowSleep) {
    for (_size i = 0; i < N; i++) {
      bodies[i]->sleepTick(time);
    }
  }
}

}
