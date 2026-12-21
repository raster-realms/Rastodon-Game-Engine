#include "../math.h"

#include "./ray.h"
#include "./sphere.h"

namespace geom {

void
sphere::post_create()
{
}

sphere::sphere(const math::vec3& center, const float radius)
  : geom::convex_collider(math::basis(center))
  , radius(radius)
{
  // post_create();
}
sphere::sphere(const math::basis& basis, const float radius)
  : geom::convex_collider(basis)
  , radius(radius)
{
  // post_create();
}
sphere::sphere(const geom::sphere& oth)
  : geom::convex_collider(oth.basis)
  , radius(oth.radius)
{
  // post_create();
}

sphere::~sphere() {}

// collider
math::vec3
sphere::support(const math::vec3& dir) const
{
  return basis.scale() * (dir.normal() * radius) + basis.pos();
}

geom::aabb
sphere::aabound()
{
  geom::aabb _aabb = geom::aabb();
  _aabb.scale(basis.scale() * math::vec3(radius));
  _aabb = _aabb * basis.rot();
  _aabb.translate(basis.pos());
  _aabb.collider = this;
  return _aabb;
}

// sphere
math::vec3
sphere::surf_normal(const math::vec3& point)
{
  return (point - basis.pos()).normal();
}

math::vec3
sphere::clossest_point(const math::vec3& p)
{
  math::vec3 sas_ = (p - basis.pos()).normal();
  return basis.scale() * sas_ * radius + basis.pos();
}

// rays
bool
sphere::raycast(const geom::ray& ray,
                const geom::collider* self,
                geom::raycast_res& res)
{
  res.reset();

  float len = find_sphere_intersection_length(ray);
  if (len < cEPS_E4)
    return false;

  res.distance = len;
  res.normal = surf_normal(ray.o + (ray.d * len));
  res.coll = this;
  res.mcoll = this;

  return true;
}

float
sphere::find_sphere_intersection_length(const geom::ray& ray) const
{
  const math::vec3 d = ray.o - basis.pos();

  float rad_ =
    (basis.scale() * ray.d * radius).length(); //??? not sure about this

  float c = d.dot(d) - rad_ * rad_;
  float b = d.dot(ray.d);
  float t = b * b - c;

  if (t < 0)
    return cINF;

  float st = math::sqrtf(t);
  t = -b - st - cEPS_E4;

  if (t <= 0)
    t = -b + st - cEPS_E4;

  return t;
}

}