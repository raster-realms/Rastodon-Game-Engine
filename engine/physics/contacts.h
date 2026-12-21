#ifndef ENGINE_PHYSICS_CONTACTS_H_
#define ENGINE_PHYSICS_CONTACTS_H_

#include "../ext.h"
#include "../math.h"

//#include "../geom.h"

#define MAX_PAIR_CONTACTS 50

namespace physics {

  class body;

  //think about leaving the body references only in the manifold
  class contact
  {
  public:
    contact();

    contact(
        const math::vec3& awr
      , const math::vec3& anorm
      , const math::vec3& atang
      , const float apenetr = 0.0f
      //, physics::body* aba = NULL
      //, physics::body* abb = NULL
      //, geom::collider* aca = NULL
      //, geom::collider* acb = NULL
      , const math::vec3& ara = math::vec3(0.0f)
      , const math::vec3& arb = math::vec3(0.0f)
     // , const math::vec3& dr = math::vec3(0.0f)
      //, const math::vec3& dvel = math::vec3(0.0f)
    );

    //physics::body* ba;
    //physics::body* bb;
    //geom::collider* ca;
    //geom::collider* cb;
    math::vec3 ra;
    math::vec3 rb;

    math::vec3 WR;//contact point in world space
    math::vec3 N;
    math::vec3 T;

    //math::vec3 DR;
    //math::vec3 DVEL;

    float penetr;
  };

  class manifold
  {
  public:
    manifold();
    physics::body* ba;
    physics::body* bb;
    physics::contact points[MAX_PAIR_CONTACTS];
    int num_points;
  };

}
#endif