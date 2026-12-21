// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_WORLD_NARROWPHASE_H_
#define ENGINE_PHYSICS_WORLD_NARROWPHASE_H_

#include "../../math.h"
#include "../../platf.h"

#include "../objects/body.h"
#include "../shapes/shape.h"
#include "../shapes/convexpoly.h"
#include "../shapes/plane.h"

#include "../solvers/solver.h"

#include "../material/contactmaterial.h"

#include "../equations/equation.h"
#include "../equations/contactequation.h"
#include "../equations/frictionequation.h"
//+aabb

namespace physics {

  class narrowphase;

  typedef bool (*_contact_resolve_func)(
      narrowphase* narrowphase
    , shape* si, shape* sj, const math::vec3& xi, const math::vec3& xj
    , const math::quat& qi, const math::quat& qj, body* bi, body* bj
    , shape* rsi, shape* rsj, bool justTest
  );//TODO: Maybe get rid of justTest parameter later. Maybe change interface to convex bodies

  class resolve_func_
  {
  public:
    resolve_func_(): fn(NULL), reverse(false) {}
    _contact_resolve_func fn;
    bool reverse;
  };
  static resolve_func_ colliders[shape::size][shape::size];

  static void setCollider(int i, int j, _contact_resolve_func fn)
  {
    if(colliders[i][j].fn == NULL) {
      colliders[i][j].fn= fn;
      colliders[i][j].reverse= false;
    }
    if(colliders[j][i].fn == NULL) {
      colliders[j][i].fn= fn;
      colliders[j][i].reverse= true;
    }
  }

  inline float vec3_distance(const math::vec3& p1, const math::vec3& p2)
  {
    float x= p1.x, y= p1.y, z= p1.z;
    float px= p2.x, py= p2.y, pz= p2.z;
    return math::sqrtf( (px-x)*(px-x) + (py-y)*(py-y) + (pz-z)*(pz-z) );
  }

  //Helper class for the world. Generates ContactEquations.
  class narrowphase
  {
  public:

    static void initColliderFuncs();

    narrowphase(physics::world* aworld);

    bool getContacts(
        body* bi, body* bj, physics::world* world
      , structs::list<contact_equation>* world_result
      , structs::list<friction_equation>* world_frictionResult
      , structs::list<contact_equation>* world_oldcontacts= NULL
    );

    void createContactEquation(
        contact_equation& c
      , physics::body* bi, physics::body* bj
      , physics::shape* si, physics::shape* sj
      , physics::shape* overrideShapeA= NULL, physics::shape* overrideShapeB= NULL
    );
    bool createFrictionEquationsFromContact(
        contact_equation* contactEquation
      , structs::list<friction_equation>& outArray
      , float forceScale = 1.0f
    );
    void createFrictionFromAverage(const _size numContacts);

    physics::world* world;
    contact_material* currentContactMaterial;

    structs::list<contact_equation>* result;
    structs::list<friction_equation>* frictionResult;

    bool enableFrictionReduction;
  };

}

#endif