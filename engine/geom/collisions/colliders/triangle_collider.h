#ifndef ENGINE_GEOM_TRIANGLE_COLLIDER_H_
#define ENGINE_GEOM_TRIANGLE_COLLIDER_H_

#include "../../prim/triangle.h"
#include "./collider.h"

namespace geom {

// One triangle as a collider, for the collision tests of convex shapes.
class triangle_collider : public geom::convex_collider
{
public:
  triangle_collider() {}
  triangle_collider(const triangle_collider& oth)
    : convex_collider(oth)
    , shape(oth.shape)
  {}

  geom::triangle shape; // moved by "basis"

  virtual math::vec3 support(const math::vec3& dir) const;
  virtual geom::aabb aabound();
  virtual math::vec3 surf_normal(const math::vec3& locat);
  virtual math::vec3 clossest_point(const math::vec3& p);
  virtual bool raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res);

  mCLONEABLE(geom::triangle_collider);

private:
  geom::triangle in_world() const;
};

} // namespace geom
#endif
