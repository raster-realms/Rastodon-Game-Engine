#include "./contacts.h"

#include "./objects/body.h"

namespace physics {

  contact::contact():
    penetr(0.0f)
    //, ba(NULL)
    //, bb(NULL)
    //, ca(NULL)
    //, cb(NULL)
  {}

  contact::contact(
      const math::vec3& awr
    , const math::vec3& anorm
    , const math::vec3& atang
    , const float apenetr
    //, physics::body* aba
    //, physics::body* abb
    //, geom::collider* aca
    //, geom::collider* acb
    , const math::vec3& ara
    , const math::vec3& arb
  ):
      WR(awr)
    , N(anorm.normal())
    , T(atang.normal())
    , penetr(apenetr)

    //, ba(aba)
    //, bb(abb)
    //, ca(aca)
    //, cb(acb)

    , ra(ara)
    , rb(arb)

    //, const math::vec3& dr
    //, const math::vec3& dvel
  {}

  manifold::manifold():
      ba(NULL)
    , bb(NULL)
    , num_points(0) 
  {}
}