#ifndef ENGINE_GEOM_TRIANGLE_H_
#define ENGINE_GEOM_TRIANGLE_H_

#include "../../math.h"

namespace geom {

// Three points. It knows no mesh and no collider (see triangle_collider).
struct triangle
{
  math::vec3 a, b, c;

  triangle() {}
  triangle(const math::vec3& pa, const math::vec3& pb, const math::vec3& pc)
    : a(pa)
    , b(pb)
    , c(pc)
  {}

  // twice the area, along the normal
  inline math::vec3 cross() const { return (b - a).cross(c - a); }
  inline math::vec3 normal() const { return cross().normal(); }
  inline math::vec3 center() const { return (a + b + c) * (1.0f / 3.0f); }
  inline float area() const { return cross().length() * 0.5f; }
  // of the tetrahedron it makes with the origin
  inline float signed_volume() const { return a.dot(b.cross(c)) / 6.0f; }

  math::vec3 closest_point(const math::vec3& p) const;

  // The weights of a, b and c for a point on the triangle. False when the
  // triangle has no area.
  bool barycentric(const math::vec3& p, float& u, float& v, float& w) const;

  // Only from the front. "dir" may have any length, "distance" is in it.
  bool raycast(const math::vec3& origin,
               const math::vec3& dir,
               float& distance) const;
};

} // namespace geom
#endif
