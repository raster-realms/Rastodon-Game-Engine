#ifndef ENGINE_GEOM_OBB_H_
#define ENGINE_GEOM_OBB_H_

#include "../../math.h"

#include "../collisions/colliders/collider.h"

#include "./aabb.h"
#include "./abox.h"

namespace geom {

// ORIENTED BOUNDING BOX
class obb
  : public geom::aBOX
  , public geom::convex_collider
{
public:
  obb();
  obb(const math::basis& basis, const math::vec3& scale);
  obb(const math::vec3& vMin, const math::vec3& vMax);
  obb(const obb& oth);
  virtual ~obb();

  // abox
  virtual const math::vec3 vmin() const { return m_ovmin; };
  virtual const math::vec3 vmax() const { return m_ovmax; };
  virtual const math::vec3 operator[](uint32 index) const;

  // collider
  // virtual void set_basis(const math::basis& basis, const math::vec3& scale=
  // math::vec3(1.0f));
  virtual math::vec3 support(const math::vec3& dir) const;
  virtual geom::aabb aabound();
  virtual math::vec3 surf_normal(const math::vec3& locat);
  virtual math::vec3 clossest_point(const math::vec3& p);

  virtual bool raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res);

  mCLONEABLE(geom::obb);

  // obb
  const geom::aabb& aabb();
  void set_vertices(const math::vec3& vmin, const math::vec3& vmax);
  // void update_vertices();
  virtual void translate(const math::vec3& offset);

protected:
  math::vec3 m_ovmin, m_ovmax;
  // math::vec3 m_vmin, m_vmax;
  geom::aabb m_aabb;
  void recalc_aabb();
};
}
#endif