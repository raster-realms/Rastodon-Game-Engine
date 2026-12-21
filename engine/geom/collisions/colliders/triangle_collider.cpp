#include "./triangle_collider.h"

namespace geom {

geom::triangle
triangle_collider::in_world() const
{
  return geom::triangle(basis * shape.a, basis * shape.b, basis * shape.c);
}

math::vec3
triangle_collider::support(const math::vec3& dir) const
{
  const math::vec3 local = basis.invrot() * dir;
  const float da = shape.a.dot(local);
  const float db = shape.b.dot(local);
  const float dc = shape.c.dot(local);
  if (da >= db && da >= dc) {
    return basis * shape.a;
  }
  return basis * (db >= dc ? shape.b : shape.c);
}

geom::aabb
triangle_collider::aabound()
{
  const geom::triangle tri = in_world();
  math::vec3 lo, hi;
  for (int i = 0; i < 3; ++i) {
    lo[i] = math::fmin(tri.a[i], math::fmin(tri.b[i], tri.c[i]));
    hi[i] = math::fmax(tri.a[i], math::fmax(tri.b[i], tri.c[i]));
  }
  geom::aabb box(lo, hi);
  box.expand(math::vec3(0.01f));
  box.collider = this;
  return box;
}

math::vec3
triangle_collider::surf_normal(const math::vec3& locat)
{
  return in_world().normal();
}

math::vec3
triangle_collider::clossest_point(const math::vec3& p)
{
  return in_world().closest_point(p);
}

bool
triangle_collider::raycast(const geom::ray& ray,
                           const geom::collider* self,
                           geom::raycast_res& res)
{
  res.reset();
  const geom::triangle tri = in_world();
  if (!is_active || !tri.raycast(ray.o, ray.d, res.distance)) {
    return false;
  }
  res.normal = tri.normal();
  res.coll = this;
  res.mcoll = this;
  return true;
}

} // namespace geom
