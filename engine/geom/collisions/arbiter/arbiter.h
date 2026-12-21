#ifndef ENGINE_GEOM_ARBITER_H_
#define ENGINE_GEOM_ARBITER_H_

#include "../colliders/collider.h"
#include "../contact.h"

#include "../../frustrum.h"

namespace geom {

  class aabb;
  class sphere;
  class plane;
  struct triangle;

  namespace collisions
  {
    class arbiter
    {
    public:
      static bool intersects(const geom::aabb& boxA, const geom::aabb& boxB, geom::contact* contact= NULL);
      static bool intersects(const geom::aabb& aabb, const geom::sphere& sph, geom::contact* contact= NULL);
      static bool intersects(const geom::aabb& aabb, const geom::plane& plane, geom::contact* contact= NULL);
      static bool intersects(const geom::aabb& aabb, const geom::triangle& trgl, geom::contact* contact= NULL);
      static bool intersects(const geom::sphere& sphA, const geom::sphere& sphB, geom::contact* contact= NULL);
      static bool intersects(const geom::sphere& sph, const geom::triangle& trgl, geom::contact* contact= NULL);
      //frustrum
      static bool intersects(const geom::frustrum& frustrum, const geom::aabb& aabb);
      static bool intersects(const geom::frustrum& frustrum, const geom::sphere& sph);

      //complex colliders
      /*template <typename X, typename Y> static bool intersects(
        const X& conva
        , const Y& convb
        , geom::contact_list* contacts=NULL
        , geom::contact::SEARCH_STACK* hist= NULL
      );*/
    };  
  }

}
#endif