#ifndef ENGINE_GEOM_CONVEXPOLYTOPE_H_
#define ENGINE_GEOM_CONVEXPOLYTOPE_H_

#include "../ext.h"
#include "../math.h"
#include "./collisions/colliders/collider.h"

namespace geom {

  class convex_polytope:
    public geom::convex_collider
  {
  public:
    convex_polytope(
      const math::vec3* pnts
      , const _size numPoints
    );
    convex_polytope(const geom::convex_polytope& oth);
    virtual ~convex_polytope();

    structs::list<math::vec3> points;
    //_size num_points;

    mCLONEABLE(convex_polytope);

    //collider
    virtual math::vec3 support(const math::vec3& dir) const;
    virtual geom::aabb aabound();
  };

}
#endif