// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./narrowphase.h"
#include "./narrowphase_resolver_funcs.h"
#include "../world/world.h"

#include "../clock.h"

#include "../../scene/visual/debug/functions.h"

namespace physics {

  narrowphase::narrowphase(physics::world* aworld):
      world(aworld)
    , currentContactMaterial(NULL)
    , enableFrictionReduction(false)
    , result(NULL), frictionResult(NULL)
  {}

  void narrowphase::createContactEquation(
      contact_equation& c
    , physics::body* bi, physics::body* bj
    , physics::shape* si, physics::shape* sj
    , physics::shape* overrideShapeA, physics::shape* overrideShapeB
  )
  {
    c= contact_equation(bi, bj);
    c.enabled= bi->collisionResponse && bj->collisionResponse && si->collisionResponse && sj->collisionResponse;

    contact_material* cm = currentContactMaterial;
    ASSERT(cm != NULL);
    c.restitution= cm->restitution;

    c.setSpookParams(cm->contactEquationStiffness, cm->contactEquationRelaxation,
                     world->last_dt > 1e-6f ? world->last_dt : 1.0f / 60.0f);

    material* matA= (si->material != NULL)? si->material: bi->material;
    material* matB= (sj->material != NULL)? sj->material: bj->material;

    if(matA!= NULL && matB!= NULL && matA->restitution >= 0.0 && matB->restitution >= 0.0) { c.restitution = matA->restitution * matB->restitution; }

    c.si= (overrideShapeA != NULL)? overrideShapeA: si;
    c.sj= (overrideShapeB != NULL)? overrideShapeB: sj;
  }

  void calc_tangents(const math::vec3& n, math::vec3& t1, math::vec3& t2)
  {
    static math::vec3 randVec= cVEC_ZERO;

    float norm = n.length();
    if(norm> cEPS_SQRT)
    {
      float inorm= 1.0/norm;
      math::vec3 n_= n*inorm;
      float nx_ = n_.x < 0.0 ? -n_.x : n_.x;
      if(nx_ < 0.9f) { randVec= math::vec3(1.0, 0.0, 0.0); t1= n_.cross(randVec); }
      else { randVec= math::vec3(0.0, 1.0, 0.0); t1= n_.cross(randVec); }
      t2= n_.cross(t1);
    }
    else { t1= math::vec3(1.0, 0.0, 0.0); t2= math::vec3(0.0, 1.0, 0.0); } //The normal length is zero, make something up
  }

  bool narrowphase::createFrictionEquationsFromContact(contact_equation* contactEquation, structs::list<friction_equation>& outArray, float forceScale)
  {
    //return false;
    ASSERT(contactEquation != NULL);
    //ASSERT(outArray.size() == 0);//TODO: remove this, one you find what the correct logic is;

    body* bodyA = contactEquation->bi;
    body* bodyB = contactEquation->bj;
    shape* shapeA = contactEquation->si;
    shape* shapeB = contactEquation->sj;

    //var world = this.world;
    contact_material* cm = currentContactMaterial;

    // If friction or restitution were specified in the material, use them
    float friction = cm->friction;
    material* matA= (shapeA->material != NULL)? shapeA->material: bodyA->material;
    material* matB= (shapeB->material != NULL)? shapeB->material: bodyB->material;
    if(matA && matB && matA->friction>= 0.0f && matB->friction>= 0.0f) { friction = matA->friction * matB->friction; }

    if(friction > 0.0f)
    {
      //Create 2 tangent equations
      float mug= friction*world->gravity.length();
      float reducedMass= bodyA->invMass + bodyB->invMass;
      if(reducedMass > 0.0f) { reducedMass = 1.0f/reducedMass; }
      const float slip = mug * reducedMass * forceScale;

      outArray.push_back(friction_equation(bodyA, bodyB, slip));
      outArray.push_back(friction_equation(bodyA, bodyB, slip));
      friction_equation& c1 = outArray[outArray.size() - 2];
      friction_equation& c2 = outArray[outArray.size() - 1];

      c1.bi= bodyA; 
      c1.bj = bodyB;

      c2.bi= bodyA;
      c2.bj= bodyB;

      c1.minForce= c2.minForce= -slip;
      c1.maxForce= c2.maxForce= slip;

      //Copy over the relative vectors
      c1.ri= contactEquation->ri;
      c1.rj= contactEquation->rj;
      c2.ri= contactEquation->ri;
      c2.rj= contactEquation->rj;

      //Construct tangents
      calc_tangents(contactEquation->ni, c1.t, c2.t);//TODO: maybe use a better method to compute the tangents
      //math::vec2_basis(contactEquation->ni, c1.t, c2.t);
      //c1.t= (c1.t+c2.t).normal();//-(bodyA->velocity- bodyA->velocity.dot(contactEquation->ni)).normal();//c1.t;
      //c2.t= c1.t;//-(bodyB->velocity- bodyB->velocity.dot(contactEquation->ni)).normal();//-c2.t;
      //Set spook params
      const float h = world->last_dt > 1e-6f ? world->last_dt : 1.0f / 60.0f;
      c1.setSpookParams(cm->frictionEquationStiffness, cm->frictionEquationRelaxation, h);
      c2.setSpookParams(cm->frictionEquationStiffness, cm->frictionEquationRelaxation, h);

      c1.enabled = c2.enabled = contactEquation->enabled;

      //::scene::visual::debug::draw_vec(bodyA->position+ c1.ri,bodyA->position+ c1.ri + c1.t);
      //::scene::visual::debug::draw_vec(bodyB->position+ c1.rj,bodyB->position+ c1.rj + c1.t);

      //::scene::visual::debug::draw_vec(bodyA->position+ c2.ri, bodyA->position+ c2.ri + c2.t, 2.0f, cCOLOR_RED);
      //::scene::visual::debug::draw_vec(bodyB->position+ c2.rj, bodyB->position+ c2.rj + c2.t, 2.0f, cCOLOR_RED);
      return true;
    }

    return false;
  }

  static void
  emit_twist_friction(narrowphase* np,
                      contact_equation* contact,
                      const math::vec3& axis,
                      const math::vec3& ri,
                      const math::vec3& rj,
                      const float rPatch)
  {
    if (np == NULL || contact == NULL || np->frictionResult == NULL || rPatch <= 1e-6f) {
      return;
    }
    contact_material* cm = np->currentContactMaterial;
    body* bodyA = contact->bi;
    body* bodyB = contact->bj;
    shape* shapeA = contact->si;
    shape* shapeB = contact->sj;
    float friction = cm->friction;
    material* matA = (shapeA->material != NULL) ? shapeA->material : bodyA->material;
    material* matB = (shapeB->material != NULL) ? shapeB->material : bodyB->material;
    if (matA && matB && matA->friction >= 0.0f && matB->friction >= 0.0f) {
      friction = matA->friction * matB->friction;
    }
    if (friction <= 0.0f) {
      return;
    }
    float mug = friction * np->world->gravity.length();
    float reducedMass = bodyA->invMass + bodyB->invMass;
    if (reducedMass > 0.0f) {
      reducedMass = 1.0f / reducedMass;
    }
    const float slip = mug * reducedMass * rPatch;
    friction_equation& tw =
      *np->frictionResult->push_back(friction_equation(bodyA, bodyB, slip));
    tw.bi = bodyA;
    tw.bj = bodyB;
    tw.ri = ri;
    tw.rj = rj;
    tw.t = axis;
    tw.torsional = true;
    tw.minForce = -slip;
    tw.maxForce = slip;
    const float h = np->world->last_dt > 1e-6f ? np->world->last_dt : 1.0f / 60.0f;
    tw.setSpookParams(cm->frictionEquationStiffness, cm->frictionEquationRelaxation, h);
    tw.enabled = contact->enabled;
  }

  //Take the average N latest contact point on the plane.
  void narrowphase::createFrictionFromAverage(const _size numContacts)
  {
    ASSERT(result != NULL && frictionResult != NULL);
    if (numContacts == 0) {
      return;
    }

    contact_equation& seed = (*result)[result->size() - 1];
    if (!createFrictionEquationsFromContact(&seed, *frictionResult, 1.0f)) {
      return;
    }

    math::vec3 averageNormal = cVEC_ZERO;
    math::vec3 averageRi = cVEC_ZERO;
    math::vec3 averageRj = cVEC_ZERO;
    for (_size i = 0; i < numContacts; i++) {
      contact_equation& c = (*result)[result->size() - 1 - i];
      averageNormal = averageNormal + c.ni;
      averageRi = averageRi + c.ri;
      averageRj = averageRj + c.rj;
    }

    const float invN = 1.0f / (float)numContacts;
    averageRi = averageRi * invN;
    averageRj = averageRj * invN;
    const float nlen = averageNormal.length();
    if (nlen > 1e-8f) {
      averageNormal = averageNormal * (1.0f / nlen);
    }

    friction_equation& f1 = (*frictionResult)[frictionResult->size() - 2];
    friction_equation& f2 = (*frictionResult)[frictionResult->size() - 1];
    f1.ri = f2.ri = averageRi;
    f1.rj = f2.rj = averageRj;
    calc_tangents(averageNormal, f1.t, f2.t);

    float rPatch2 = 0.0f;
    for (_size i = 0; i < numContacts; i++) {
      contact_equation& c = (*result)[result->size() - 1 - i];
      math::vec3 d = c.ri - averageRi;
      d = d - averageNormal * d.dot(averageNormal);
      const float d2 = d.length2();
      if (d2 > rPatch2) {
        rPatch2 = d2;
      }
    }
    float rPatch = math::sqrtf(rPatch2);
    if (rPatch < 1e-4f) {
      float ra = seed.si != NULL ? seed.si->boundingSphereRadius : 0.0f;
      float rb = seed.sj != NULL ? seed.sj->boundingSphereRadius : 0.0f;
      float rMin = ra;
      if (rb > 0.0f && (rMin <= 0.0f || rb < rMin)) {
        rMin = rb;
      }
      rPatch = 0.2f * rMin;
    } else {
      rPatch *= 0.35f;
    }

    emit_twist_friction(this, &seed, averageNormal, averageRi, averageRj, rPatch);
  }

  //Generate all contacts between a list of body pairs
  bool narrowphase::getContacts(
      body* bi, body* bj, physics::world* world
    , structs::list<contact_equation>* world_result
    , structs::list<friction_equation>* world_frictionResult
    , structs::list<contact_equation>* world_oldcontacts
  )
  {
    //var tmpVec1 = new Vec3();
    //var tmpVec2 = new Vec3();
    //var tmpQuat1 = new Quaternion();
    //var tmpQuat2 = new Quaternion();

    //Save old contact objects
    //this.contactPointPool = oldcontacts;
    //this.frictionEquationPool = frictionPool;

    //Set array references
    ASSERT(world != NULL && world_result != NULL && world_frictionResult != NULL);
    result = world_result;
    frictionResult = world_frictionResult;

    math::quat qi= math::quat(), qj= math::quat();
    math::vec3 xi= cVEC_ZERO, xj= cVEC_ZERO;

    //Get contact material
    contact_material* bodyContactMaterial= NULL;
    if(bi->material && bj->material) { bodyContactMaterial= world->getContactMaterial(bi->material, bj->material); }

    bool justTest=
    (
         ( (bi->type & body::KINEMATIC) && (bj->type & body::STATIC) )
      || ( (bi->type & body::STATIC) && (bj->type & body::KINEMATIC) )
      || ( (bi->type & body::KINEMATIC) && (bj->type & body::KINEMATIC) )
    );

    for(_size i= 0; i< bi->shapes.size(); i++)
    {
      qi= bi->quaternion*bi->shapeOrientations[i];//bi.quaternion.mult(bi.shapeOrientations[i], qi);
      xi= bi->quaternion*bi->shapeOffsets[i];//bi.quaternion.vmult(bi.shapeOffsets[i], xi);

      xi= xi + bi->position;
      physics::shape* si = bi->shapes[i];

      for(_size j= 0; j< bj->shapes.size(); j++)
      {
        // Compute world transform of shapes
        qj= bj->quaternion*bj->shapeOrientations[j];
        xj= bj->quaternion*bj->shapeOffsets[j];
        xj= xj + bj->position;
        shape* sj= bj->shapes[j];

        if (!((bi->collisionFilterMask & bj->collisionFilterGroup) &&
              (bj->collisionFilterMask & bi->collisionFilterGroup))) {
          continue;
        }
        float reach = si->boundingSphereRadius + sj->boundingSphereRadius;
        const float dt = world->last_dt > 1e-6f ? world->last_dt : (1.0f / 60.0f);
        if (bi->type == body::DYNAMIC) {
          reach += bi->velocity.length() * dt;
        }
        if (bj->type == body::DYNAMIC) {
          reach += bj->velocity.length() * dt;
        }
        if (vec3_distance(xi, xj) > reach) {
          continue;
        }

        //Get collision material
        contact_material* shapeContactMaterial= NULL;
        if(si->material && sj->material) { shapeContactMaterial= world->getContactMaterial(si->material, sj->material); }

        currentContactMaterial= shapeContactMaterial;
        if(currentContactMaterial == NULL) currentContactMaterial= bodyContactMaterial;
        if(currentContactMaterial == NULL) currentContactMaterial= &world->defaultContactMaterial;

        //Get contacts
        _contact_resolve_func resolver= colliders[si->type][sj->type].fn;
        //var resolver = this[si.type | sj.type];

        if(resolver)
        {
          bool retval = false;
          if (si->type <= sj->type) {
            retval= resolver(this, si, sj, xi, xj, qi, qj, bi, bj, si, sj, justTest);
          } else {
            retval= resolver(this, sj, si, xj, xi, qj, qi, bj, bi, sj, si, justTest);
          }

          if(retval && justTest)
          {
            ASSERT(false);
          }
        }
      }
    }

    return false;
  }

}