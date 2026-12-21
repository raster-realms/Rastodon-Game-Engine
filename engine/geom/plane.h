#ifndef ENGINE_GEOM_PLANE_H_
#define ENGINE_GEOM_PLANE_H_

#include "../math.h"
#include "./ray.h"

#include "./collisions/colliders/collider.h"

#include "../physics/simulation.h"

namespace geom {
class plane : public geom::convex_collider
{
public:
  plane();
  plane(const math::vec3& normal); //, const float offset);
  plane(const plane& oth);

  virtual ~plane();

  math::vec2 m_ovmin;
  math::vec2 m_ovmax;

  virtual geom::aabb aabound();
  virtual math::vec3 clossest_point(const math::vec3& p);
  virtual math::vec3 surf_normal(const math::vec3& locat);

  inline const math::vec3& normal() const { return basis.up(); }

  virtual bool is_inside(const math::vec3& point) const;

  // rays
  virtual bool raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res);

  math::vec3 support(const math::vec3& dir) const;

  mCLONEABLE(geom::plane);
};

}
#endif
