#include "./gjk.h"
#include "../collider.h"

namespace geom {
namespace gjk {

support_point::support_point(uint32 uniqueId)
  : uniqueId(uniqueId)
{
}

simplex::simplex()
  : a(_simplex[0])
  , b(_simplex[1])
  , c(_simplex[2])
  , d(_simplex[3])
{
  clear();
}

void
simplex::clear()
{
  num = 0;
}

void
simplex::set(support_point a, support_point b, support_point c, support_point d)
{
  num = 4;
  this->a = a;
  this->b = b;
  this->c = c;
  this->d = d;
}
void
simplex::set(support_point a, support_point b, support_point c)
{
  num = 3;
  this->a = a;
  this->b = b;
  this->c = c;
}
void
simplex::set(support_point a, support_point b)
{
  num = 2;
  this->a = a;
  this->b = b;
}
void
simplex::set(support_point a)
{
  num = 1;
  this->a = a;
}

void
simplex::push(support_point p)
{
  num = math::fmin(num + 1, 4);
  for (int i = num - 1; i > 0; i--)
    _simplex[i] = _simplex[i - 1];
  _simplex[0] = p;
}

epa_triangle::epa_triangle(const support_point& a,
                   const support_point& b,
                   const support_point& c)
{
  points[0] = a;
  points[1] = b;
  points[2] = c;
  n = (b.v - a.v).cross(c.v - a.v).normal();
}

epa_edge::epa_edge(const support_point& a, const support_point& b)
{
  points[0] = a;
  points[1] = b;
}

support_point
generate_support(math::vec3 directionWorld,
                const geom::convex_collider* volumeA,
                const geom::convex_collider* volumeB,
                uint32* uniqueIdCounter)
{
  // const Matrix& volumeA_toWorld =
  // volumeA->collision_detection.mtxColliderToWorld; const Matrix&
  // volumeB_toWorld = volumeB->collision_detection.mtxColliderToWorld;

  directionWorld = directionWorld.normal();

  support_point ret(uniqueIdCounter ? (*uniqueIdCounter)++ : 0);
  ret.supports[0] = volumeA->support(directionWorld);
  ret.supports[1] = volumeB->support(-directionWorld);

  const math::vec3 skinInDirection =
    directionWorld * GJK_SKIN_WIDTH; // lat_physics.collisionSkinWidth;

  ret.v =
    (ret.supports[0] + skinInDirection) - (ret.supports[1] - skinInDirection);
  return ret;
}

// TODO: simply use the triangle static method, instead of this method
void
barycentric(const math::vec3& p,
            const math::vec3& a,
            const math::vec3& b,
            const math::vec3& c,
            float* u,
            float* v,
            float* w)
{
  // code from Crister Erickson's Real-Time Collision Detection
  math::vec3 v0 = b - a, v1 = c - a, v2 = p - a;
  float d00 = v0.dot(v0);
  float d01 = v0.dot(v1);
  float d11 = v1.dot(v1);
  float d20 = v2.dot(v0);
  float d21 = v2.dot(v1);
  float denom = d00 * d11 - d01 * d01;
  *v = (d11 * d20 - d01 * d21) / denom;
  *w = (d00 * d21 - d01 * d20) / denom;
  *u = 1.0f - *v - *w;
}

bool
extrapolate_contact_information(const epa_triangle* triangle,
                              contact_basic_data* contactData)
{
  // project the origin onto the triangle
  const float distanceFromOrigin = triangle->n.dot(triangle->points[0].v);

  // calculate the barycentric coordinates of the closest triangle with respect
  // to the projection of the origin onto the triangle
  float bary_u, bary_v, bary_w;
  barycentric(triangle->n * distanceFromOrigin,
              triangle->points[0].v,
              triangle->points[1].v,
              triangle->points[2].v,
              &bary_u,
              &bary_v,
              &bary_w);

  // barycentric can fail and generate invalid coordinates, if this happens
  // return false
  if (!(bary_u == bary_u) || !(bary_v == bary_v) || !(bary_w == bary_w)) {
    return false;
  }

  // if any of the barycentric coefficients have a magnitude greater than 1,
  // then the origin is not within the triangular prism described by 'triangle'
  // thus, there is no collision here, return false
  if (math::fabs(bary_u) > 1.0f || math::fabs(bary_v) > 1.0f ||
      math::fabs(bary_w) > 1.0f) {
    return false;
  }

  // collision point on object a in world space
  const math::vec3 point((triangle->points[0].supports[0]) * bary_u +
                         (triangle->points[1].supports[0]) * bary_v +
                         (triangle->points[2].supports[0]) * bary_w);

  // collision normal
  const math::vec3 normal_ = -triangle->n;
  const math::vec3 tangent_ =
    (triangle->points[1].v - triangle->points[0].v).normal();

  // penetration depth
  const float penetrationDepth = distanceFromOrigin;

  contactData->point = point - normal_ * GJK_SKIN_WIDTH;
  contactData->normal = normal_;
  contactData->tangent = tangent_;
  contactData->penetration = penetrationDepth - GJK_SKIN_WIDTH * 2.0f;

  // copy data necessary for contact persistence into the contactData structure
  for (uint8 i = 0; i < 2; i++) {
    for (uint8 j = 0; j < 3; j++) {
      contactData->triangle_supports[i][j] = triangle->points[j].supports[i];
    }
  }
  return true;
}

bool
extrapolate_contact_information(contact_basic_data* contactData)
{
  support_point supports[3];

  for (uint8 i = 0; i < 3; i++) {
    supports[i].supports[0] = contactData->triangle_supports[0][i];
    supports[i].supports[1] = contactData->triangle_supports[1][i];
    supports[i].v = supports[i].supports[0] - supports[i].supports[1];
  }

  epa_triangle triangle(supports[0], supports[1], supports[2]);

  // actually extrapolate contact information
  return extrapolate_contact_information(&triangle, contactData);
}

#define gjk_simtest(v) ((v.dot(ao)) > 0)

bool
perform_gjk_intersection_test(simplex* inout_simplex,
                           contact_basic_data* in_contactData,
                           uint32* uniqueIdCounter)
{
  simplex& sim = *inout_simplex;

  const unsigned _EXIT_ITERATION_LIMIT = 20;
  unsigned _EXIT_ITERATION_NUM = 0;

  // build the initial simplex, a single support point in an arbitrary position
  sim.clear();
  math::vec3 dir = cGLOBAL_VEC_FORWARD;
  support_point s = generate_support(dir,
                                   in_contactData->colliders[0],
                                   in_contactData->colliders[1],
                                   uniqueIdCounter);
  if (math::fabs(dir.dot(s.v)) >= s.v.length() * 0.8f) {
    // the chosen initial direction is invalid, will produce (0,0,0) for a
    // subsequent direction later, try a different arbitrary direction
    dir = cGLOBAL_VEC_SIDE;
    s = generate_support(dir,
                        in_contactData->colliders[0],
                        in_contactData->colliders[1],
                        uniqueIdCounter);
  }
  sim.push(s);
  dir = -s.v;

  // iteratively attempt to build a simplex that encloses the origin
  while (true) {
    if (_EXIT_ITERATION_NUM++ >= _EXIT_ITERATION_LIMIT)
      return false;

    // error, for some reason the direction vector is broken
    if (dir.length2() <= 0.0001f)
      return false;

    // get the next point in the direction of the origin
    support_point a = generate_support(dir,
                                     in_contactData->colliders[0],
                                     in_contactData->colliders[1],
                                     uniqueIdCounter);

    // early out: if a.v dot d is less than zero that means that the new point
    // did not go past the origin and thus there is no intersection
    const float proj = a.v.dot(dir);
    if (proj < 0)
      return false;
    sim.push(a);

    const math::vec3 ao = -sim.a.v;

    bool _triangleSimplex_needToTestAboveBelow =
      true; // used to skip a calculation in the tetrahedron case

    // simplex tests
    if (sim.num == 2) {
      // simplex is a line, being here means that the early out was passed, and
      // thus the origin must be between point a and b search direction is
      // perpendicular to ab and coplanar with ao

      const math::vec3 ab = (sim.b.v - sim.a.v);
      dir = ab.cross(ao).cross(ab);
      continue;
    } else if (sim.num == 3) {
    jmp_triangleSimplex: // used used in the sim.num == 4 case

      // simplex is a triangle
      const math::vec3 ab = (sim.b.v - sim.a.v);
      const math::vec3 ac = (sim.c.v - sim.a.v);
      const math::vec3 abc = ab.cross(ac);

      if (gjk_simtest(ab.cross(abc))) {
        // origin is in front of segment ab
        // we already know that the origin is in front of segment bc and behind
        // the projection of segment bc onto point a this is because point a is
        // the support in the direction of bc's normal

        // [a b] ab % ao % ab
        sim.set(sim.a, sim.b);
        dir = ab.cross(ao).cross(ab);
      } else {
        if (gjk_simtest(abc.cross(ac))) {
          // origin is in front of segment ac
          // just as above, we know that the origin in in front of segment bc
          // and behind ...

          // [a c] ac % ao % ac
          sim.set(sim.a, sim.c);
          dir = ac.cross(ao).cross(ac);
        } else {
          // if we have been redirected to the triangle case by the tetrahedron
          // case this test is unnecessary because we know the origin is above
          // the triangle already
          if (!_triangleSimplex_needToTestAboveBelow || gjk_simtest(abc)) {
            // origin is above the triangle

            // [a b c] abc
            // sim.set(sim.a,sim.b,sim.a); it is already equal to this
            dir = abc;
          } else {
            // origin is below the triangle

            // [a c b] -abc
            sim.set(sim.a, sim.c, sim.b);
            dir = -abc;
          }
        }
      }
      continue;
    } else { // == 4
             // the simplex is a tetrahedron, must check if it is outside any of
             // the side triangles, (abc, acd, adb) if it is then set the
             // simplex equal to that triangle and jump back up to the triangle
             // case, otherwise we know there is an intersection and exit

      // check the triangles (abc,acd,adb), scoped as the temporary variables
      // used here will no longer be valid afterward
      ;
      {
        const math::vec3 ab = (sim.b.v - sim.a.v);
        const math::vec3 ac = (sim.c.v - sim.a.v);

        if (gjk_simtest(ab.cross(ac))) {
          // origin is in front of triangle abc, simplex is already what it
          // needs to be [a b c] goto jmp_triangleSimplex
          sim.num = 3;
          _triangleSimplex_needToTestAboveBelow = false;
          goto jmp_triangleSimplex;
        }

        const math::vec3 ad = (sim.d.v - sim.a.v);

        if (gjk_simtest(ac.cross(ad))) {
          // origin is in front of triangle acd, simplex is set to this triangle
          // [a c d] goto jmp_triangleSimplex
          sim.set(sim.a, sim.c, sim.d);
          _triangleSimplex_needToTestAboveBelow = false;
          goto jmp_triangleSimplex;
        }
        if (gjk_simtest(ad.cross(ab))) {
          // origin is in front of triangle adb, simplex is set to this triangle
          // [a d b] goto jmp_triangleSimplex
          sim.set(sim.a, sim.d, sim.b);
          _triangleSimplex_needToTestAboveBelow = false;
          goto jmp_triangleSimplex;
        }

        // intersection confirmed, break from the loop
        break;
      }
    }
  }

  return true;
}
#undef gjk_simtest

bool
perform_epa_manifold_extraction(const simplex* in_initialSimplex,
                             contact_basic_data* inout_contactData,
                             uint32* uniqueIdCounter)
{

  bool res__ = false;

  const float _EXIT_GROWTH_THRESHOLD = 0.001f;
  const unsigned _EXIT_ITERATION_LIMIT = 30;
  unsigned _EXIT_ITERATION_CUR = 0;

  structs::list<epa_triangle*> lst_triangles;
  structs::list<epa_edge*> lst_edges;

  auto lam_addEdge = [&](const support_point& a, const support_point& b) -> void {
    for (auto it = lst_edges.begin(); it != lst_edges.end(); it++) {
      if ((*it)->points[0].uniqueId == b.uniqueId &&
          (*it)->points[1].uniqueId == a.uniqueId) {
        // opposite edge found, remove it and do not add new one
        epa_edge* edj_ = *it;
        lst_edges.remove(it);
        mSAFE_DELETE(edj_);
        return;
      }
    }
    lst_edges.push_back(new epa_edge(a, b));
  };

  // add the GJK simplex triangles to the list
  lst_triangles.push_back(new epa_triangle(
    in_initialSimplex->a, in_initialSimplex->b, in_initialSimplex->c));
  lst_triangles.push_back(new epa_triangle(
    in_initialSimplex->a, in_initialSimplex->c, in_initialSimplex->d));
  lst_triangles.push_back(new epa_triangle(
    in_initialSimplex->a, in_initialSimplex->d, in_initialSimplex->b));
  lst_triangles.push_back(new epa_triangle(
    in_initialSimplex->b, in_initialSimplex->d, in_initialSimplex->c));

  while (true) {
    if (_EXIT_ITERATION_CUR++ >= _EXIT_ITERATION_LIMIT) {
      res__ = false;
      goto mark_return_res;
    }

    // find closest triangle to origin
    structs::list<epa_triangle*>::itt closestTriangle_it = lst_triangles.end();
    float closestTriangle_dst = 1e12;
    for (auto it = lst_triangles.begin(); it != lst_triangles.end(); it++) {
      float dst = ((*it)->n.dot((*it)->points[0].v));
      if (dst < closestTriangle_dst) {
        closestTriangle_dst = dst;
        closestTriangle_it = it;
      }
    }

    // debug: when dist is nan this breaks
    if (closestTriangle_it == lst_triangles.end()) {
      res__ = false;
      goto mark_return_res;
    }
    ASSERT(closestTriangle_it != lst_triangles.end());

    // get the next support point in front of the current triangle, away from
    // the origin
    const support_point entry_new_support =
      generate_support((*closestTriangle_it)->n,
                      inout_contactData->colliders[0],
                      inout_contactData->colliders[1],
                      uniqueIdCounter);

    // checks how much further this new point will take us from the origin
    // if it is not far enough then we assume we have found the closest triangle
    // on the hull from the origin
    const float newDst = (*closestTriangle_it)->n.dot(entry_new_support.v);
    const float growth = newDst - closestTriangle_dst;
    if ((growth < _EXIT_GROWTH_THRESHOLD)) {
      {
        res__ =
          extrapolate_contact_information(*closestTriangle_it, inout_contactData);
        goto mark_return_res;
      }
      break;
    }

    for (auto it = lst_triangles.begin(); it != lst_triangles.end();) {
      // can this face be 'seen' by entry_new_support?
      if (((*it)->n.dot(entry_new_support.v - (*it)->points[0].v)) > 0) {
        lam_addEdge((*it)->points[0], (*it)->points[1]);
        lam_addEdge((*it)->points[1], (*it)->points[2]);
        lam_addEdge((*it)->points[2], (*it)->points[0]);

        epa_triangle* trngl_ = *it;
        it = lst_triangles.remove(it);
        mSAFE_DELETE(trngl_);
        continue;
      }
      it++;
    }

    // create new triangles from the edges in the edge list
    for (auto it = lst_edges.begin(); it != lst_edges.end(); it++) {
      lst_triangles.push_back(
        new epa_triangle(entry_new_support, (*it)->points[0], (*it)->points[1]));
    }

    for (auto it = lst_edges.begin(); it != lst_edges.end(); it++) {
      mSAFE_DELETE(*it);
    }
    lst_edges.clear_size();
  }

mark_return_res:
  for (auto it = lst_edges.begin(); it != lst_edges.end(); it++) {
    mSAFE_DELETE(*it);
  }
  for (auto tit = lst_triangles.begin(); tit != lst_triangles.end(); tit++) {
    mSAFE_DELETE(*tit);
  }
  lst_edges.clear_size();
  lst_triangles.clear_size();
  return res__;
}

}
}