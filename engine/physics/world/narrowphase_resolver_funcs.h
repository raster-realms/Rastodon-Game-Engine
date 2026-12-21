// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "../../scene/visual/debug/functions.h"
#include "../shapes/box.h"
#include "../shapes/sphere.h"
#include "./narrowphase.h"
#include "../world/world.h"
namespace physics {

bool convexConvex(narrowphase* narrowphase, convex_polyhedron* si,
                  convex_polyhedron* sj, const math::vec3& xi,
                  const math::vec3& xj, const math::quat& qi,
                  const math::quat& qj, body* bi, body* bj, shape* rsi = NULL,
                  shape* rsj = NULL, bool justTest = false,
                  structs::list<_size>* faceListA = NULL,
                  structs::list<_size>* faceListB = NULL);
bool boxBox(narrowphase* narrowphase, shape* si, shape* sj,
            const math::vec3& xi, const math::vec3& xj, const math::quat& qi,
            const math::quat& qj, body* bi, body* bj, shape* rsi = NULL,
            shape* rsj = NULL, bool justTest = false);
bool boxConvex(narrowphase* narrowphase, shape* si, shape* sj,
               const math::vec3& xi, const math::vec3& xj, const math::quat& qi,
               const math::quat& qj, body* bi, body* bj, shape* rsi = NULL,
               shape* rsj = NULL, bool justTest = false);
bool boxParticle(narrowphase* narrowphase, shape* si, shape* sj,
                 const math::vec3& xi, const math::vec3& xj,
                 const math::quat& qi, const math::quat& qj, body* bi, body* bj,
                 shape* rsi = NULL, shape* rsj = NULL, bool justTest = false);
bool sphereSphere(narrowphase* narrowphase, shape* si, shape* sj,
                  const math::vec3& xi, const math::vec3& xj,
                  const math::quat& qi, const math::quat& qj, body* bi, body* bj,
                  shape* rsi = NULL, shape* rsj = NULL, bool justTest = false);
bool sphereBox(narrowphase* narrowphase, shape* si, shape* sj,
               const math::vec3& xi, const math::vec3& xj, const math::quat& qi,
               const math::quat& qj, body* bi, body* bj, shape* rsi = NULL,
               shape* rsj = NULL, bool justTest = false);

void narrowphase::initColliderFuncs() {
  setCollider(shape::sphere, shape::sphere, &sphereSphere);
  setCollider(shape::sphere, shape::BOX, &sphereBox);
  setCollider(shape::BOX, shape::BOX, &boxBox);
  setCollider(shape::BOX, shape::CONVEXPOLYHEDRON, &boxConvex);
  setCollider(shape::BOX, shape::PARTICLE, &boxParticle);
}

static void
emit_contact(narrowphase* narrowphase,
             body* bi,
             body* bj,
             shape* si,
             shape* sj,
             shape* rsi,
             shape* rsj,
             const math::vec3& ni,
             const math::vec3& pi_world,
             const math::vec3& pj_world)
{
  contact_equation r(bi, bj);
  narrowphase->createContactEquation(r, bi, bj, si, sj, rsi, rsj);
  r.ni = ni;
  r.ri = pi_world - bi->position;
  r.rj = pj_world - bj->position;
  narrowphase->result->push_back(r);
  if (!narrowphase->enableFrictionReduction) {
    narrowphase->createFrictionEquationsFromContact(
      &r, *narrowphase->frictionResult);
  }
}

bool boxBox(narrowphase* narrowphase, shape* si, shape* sj,
            const math::vec3& xi, const math::vec3& xj, const math::quat& qi,
            const math::quat& qj, body* bi, body* bj, shape* rsi, shape* rsj,
            bool justTest) {
  ASSERT(si->type == shape::shape_type::BOX &&
         sj->type == shape::shape_type::BOX);

  box* sib_ = mSTAT_CAST(box*, si);
  box* sjb_ = mSTAT_CAST(box*, sj);

  sib_->convexPolyhedronRepresentation->material = si->material;
  sjb_->convexPolyhedronRepresentation->material = sj->material;
  sib_->convexPolyhedronRepresentation->collisionResponse =
      si->collisionResponse;
  sjb_->convexPolyhedronRepresentation->collisionResponse =
      sj->collisionResponse;

  return convexConvex(narrowphase, sib_->convexPolyhedronRepresentation,
                      sjb_->convexPolyhedronRepresentation, xi, xj, qi, qj, bi,
                      bj, si, sj, justTest);
}

bool boxConvex(narrowphase* narrowphase, shape* si, shape* sj,
               const math::vec3& xi, const math::vec3& xj, const math::quat& qi,
               const math::quat& qj, body* bi, body* bj, shape* rsi, shape* rsj,
               bool justTest) {
  ASSERT(si->type == shape::shape_type::BOX &&
         sj->type == shape::shape_type::CONVEXPOLYHEDRON);

  box* sib_ = mSTAT_CAST(box*, si);
  sib_->convexPolyhedronRepresentation->material = si->material;
  sib_->convexPolyhedronRepresentation->collisionResponse =
      si->collisionResponse;

  physics::convex_polyhedron* sjc_ = mSTAT_CAST(physics::convex_polyhedron*, sj);

  return convexConvex(narrowphase, sib_->convexPolyhedronRepresentation, sjc_,
                      xi, xj, qi, qj, bi, bj, si, sj, justTest);
}

static bool
sphereBoxSurfaceAt(const math::vec3& xi,
                   const math::vec3& xj,
                   const math::quat& qj,
                   const math::vec3& he,
                   const float queryR,
                   math::vec3& outN,
                   math::vec3& outClosestWorld)
{
  const math::vec3 local = qj.conjugate() * (xi - xj);
  math::vec3 closest(math::clamp(local.x, -he.x, he.x),
                     math::clamp(local.y, -he.y, he.y),
                     math::clamp(local.z, -he.z, he.z));
  const math::vec3 delta = local - closest;
  const float dist2 = delta.length2();
  if (dist2 < 1e-12f) {
    const float dx = he.x - math::fabsf(local.x);
    const float dy = he.y - math::fabsf(local.y);
    const float dz = he.z - math::fabsf(local.z);
    math::vec3 nloc;
    if (dx <= dy && dx <= dz) {
      nloc = math::vec3(local.x >= 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f);
      closest.x = nloc.x * he.x;
    } else if (dy <= dz) {
      nloc = math::vec3(0.0f, local.y >= 0.0f ? 1.0f : -1.0f, 0.0f);
      closest.y = nloc.y * he.y;
    } else {
      nloc = math::vec3(0.0f, 0.0f, local.z >= 0.0f ? 1.0f : -1.0f);
      closest.z = nloc.z * he.z;
    }
    outN = qj * nloc;
    outClosestWorld = xj + qj * closest;
    return true;
  }

  const float dist = math::sqrtf(dist2);
  if (dist > queryR) {
    return false;
  }
  outN = qj * (delta * (1.0f / dist));
  outClosestWorld = xj + qj * closest;
  return true;
}

bool sphereSphere(narrowphase* narrowphase,
                  shape* si,
                  shape* sj,
                  const math::vec3& xi,
                  const math::vec3& xj,
                  const math::quat& qi,
                  const math::quat& qj,
                  body* bi,
                  body* bj,
                  shape* rsi,
                  shape* rsj,
                  bool justTest)
{
  (void)qi;
  (void)qj;
  ASSERT(si->type == shape::shape_type::sphere &&
         sj->type == shape::shape_type::sphere);

  sphere* sa = mSTAT_CAST(sphere*, si);
  sphere* sb = mSTAT_CAST(sphere*, sj);
  math::vec3 n = xj - xi;
  const float dist2 = n.length2();
  const float rsum = sa->radius + sb->radius;
  if (dist2 > rsum * rsum) {
    return false;
  }
  if (justTest) {
    return true;
  }

  float dist = math::sqrtf(dist2);
  if (dist < 1e-8f) {
    n = math::vec3(0.0f, 0.0f, 1.0f);
    dist = 0.0f;
  } else {
    n = n * (1.0f / dist);
  }

  emit_contact(narrowphase, bi, bj, si, sj, rsi, rsj, n, xi + n * sa->radius,
               xj - n * sb->radius);
  if (narrowphase->enableFrictionReduction) {
    narrowphase->createFrictionFromAverage(1);
  }
  return true;
}

bool sphereBox(narrowphase* narrowphase,
               shape* si,
               shape* sj,
               const math::vec3& xi,
               const math::vec3& xj,
               const math::quat& qi,
               const math::quat& qj,
               body* bi,
               body* bj,
               shape* rsi,
               shape* rsj,
               bool justTest)
{
  (void)qi;
  ASSERT(si->type == shape::shape_type::sphere &&
         sj->type == shape::shape_type::BOX);

  sphere* sph = mSTAT_CAST(sphere*, si);
  physics::box* box = mSTAT_CAST(physics::box*, sj);
  const float r = sph->radius;
  const math::vec3 he = box->halfExtents;

  math::vec3 n = cVEC_ZERO;
  math::vec3 closest_world = cVEC_ZERO;
  if (!sphereBoxSurfaceAt(xi, xj, qj, he, r, n, closest_world)) {
    return false;
  }

  if (justTest) {
    return true;
  }

  n = -n;
  emit_contact(narrowphase, bi, bj, si, sj, rsi, rsj, n, xi + n * r,
               closest_world);
  if (narrowphase->enableFrictionReduction) {
    narrowphase->createFrictionFromAverage(1);
  }
  return true;
}

bool boxParticle(narrowphase* narrowphase, shape* si, shape* sj,
                 const math::vec3& xi, const math::vec3& xj,
                 const math::quat& qi, const math::quat& qj, body* bi, body* bj,
                 shape* rsi, shape* rsj, bool justTest) {
  ASSERT(false);
  return false;
  /*si.convexPolyhedronRepresentation.material = si.material;
  si.convexPolyhedronRepresentation.collisionResponse = si.collisionResponse;
  return
  this.convexParticle(si.convexPolyhedronRepresentation,sj,xi,xj,qi,qj,bi,bj,si,sj,justTest);*/
}

bool convexConvex(narrowphase* narrowphase, convex_polyhedron* si,
                  convex_polyhedron* sj, const math::vec3& xi,
                  const math::vec3& xj, const math::quat& qi,
                  const math::quat& qj, body* bi, body* bj, shape* rsi,
                  shape* rsj, bool justTest, structs::list<_size>* faceListA,
                  structs::list<_size>* faceListB) {
  ASSERT(narrowphase != NULL);
  math::vec3 sepAxis = cVEC_ZERO;  // var sepAxis = convexConvex_sepAxis;
  ASSERT(si->type == shape::shape_type::CONVEXPOLYHEDRON &&
         sj->type == shape::shape_type::CONVEXPOLYHEDRON);

  // physics::convex_polyhedron* sic_= mSTAT_CAST(physics::convex_polyhedron*,
  // si); physics::convex_polyhedron* sjc_=
  // mSTAT_CAST(physics::convex_polyhedron*, sj);

  float reach = si->boundingSphereRadius + sj->boundingSphereRadius;
  if (vec3_distance(xi, xj) > reach) {
    return false;
  }

  if (si->findSeparatingAxis(sj, xi, qi, xj, qj, sepAxis, faceListA,
                             faceListB)) {
    structs::list<contact_point_> res;
    math::vec3 q = cVEC_ZERO;

    si->clipAgainstHull(xi, qi, sj, xj, qj, sepAxis, -100.0f, 100.0f, res);
    _size numContacts = 0;
    for (_size j = 0; j < res.size(); j++) {
      if (justTest) {
        return true;
      }
      contact_equation r(bi, bj);
      narrowphase->createContactEquation(r, bi, bj, si, sj, rsi, rsj);
      math::vec3& ri = r.ri;
      math::vec3& rj = r.rj;

      r.ni = -sepAxis;
      q = -res[j].normal * res[j].depth;
      ri = res[j].point + q;
      rj = res[j].point;

      // Contact points are in world coordinates. transform back to relative
      ri = ri - xi;
      rj = rj - xj;

      // Make relative to bodies
      ri = ri + xi;
      ri = ri - bi->position;
      rj = rj + xj;
      rj = rj - bj->position;

#ifdef ENV_MODE_DEBUG
      ::scene::visual::debug::draw_vec(bi->position + ri,
                                     bi->position + ri + r.ni, 2.0f, false,
                                     cCOLOR_WHITE);
      ::scene::visual::debug::draw_vec(bj->position + rj,
                                     bj->position + rj + r.ni, 2.0f, false,
                                     cCOLOR_WHITE);

      ::scene::visual::debug::draw_vec(
          bi->position + ri, bi->position + ri + r.ni, 2.0f, false, cCOLOR_RED);
      ::scene::visual::debug::draw_vec(
          bj->position + rj, bj->position + rj + r.ni, 2.0f, false, cCOLOR_RED);
#endif

      narrowphase->result->push_back(r);
      numContacts++;
      if (!narrowphase->enableFrictionReduction) {
        narrowphase->createFrictionEquationsFromContact(
            &r, *narrowphase->frictionResult);
      }
    }

    if (narrowphase->enableFrictionReduction && numContacts > 0) {
      narrowphase->createFrictionFromAverage(numContacts);
    }
    return numContacts > 0;
  }
  return false;
}

}  // namespace physics