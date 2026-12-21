#ifndef ENGINE_GEOM_CYLINDER_H_
#define ENGINE_GEOM_CYLINDER_H_

#include "../math.h"
#include "./collisions/colliders/collider.h"

namespace geom {

  class cylinder:
    public geom::convex_collider
  {
  public:
    cylinder(
        const math::basis& basis, const float zbase= 0.0f
      , const float zcap= 1.0f, const float radius= 1.0f
    );
    cylinder(const geom::cylinder& oth);
    virtual ~cylinder();

    float radius, z_base, z_cap;

    mCLONEABLE(geom::cylinder);

    //collider
    virtual math::vec3 support(const math::vec3& dir) const;
    virtual geom::aabb aabound();

    virtual math::vec3 surf_normal(const math::vec3& locat);
  };

}
#endif
