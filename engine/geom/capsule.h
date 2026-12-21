#ifndef ENGINE_GEOM_CAPSULE_H_
#define ENGINE_GEOM_CAPSULE_H_

#include "../math.h"
#include "./collisions/colliders/collider.h"

namespace geom {

class capsule : public geom::convex_collider
{
public:
  capsule(const math::basis& basis,
          const float zbase = 0.0f,
          const float zcap = 1.0f,
          const float radius = 1.0f);
  capsule(const geom::capsule& oth);
  virtual ~capsule();

  float radius, z_base, z_cap;

  // collider
  virtual math::vec3 support(const math::vec3& dir) const;
  virtual geom::aabb aabound();

  mCLONEABLE(geom::capsule);
};

}
#endif
