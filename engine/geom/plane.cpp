#include "../math.h"

#include "./plane.h"
#include "./ray.h"

// #include <ode/objects.h>

namespace geom {

plane::plane()
  : geom::convex_collider()
{
  math::vec3 rght, dir;
  math::vec2_basis(cGLOBAL_VEC_UP, dir, rght);
  basis.set(dir, cGLOBAL_VEC_UP, rght);
}
plane::plane(const math::vec3& normal //,
             // const float offset
             )
  : geom::convex_collider()
//, obj_(NULL)
//, offset(offset)
{

  math::vec3 rght, dir;
  math::vec2_basis(normal, dir, rght);
  basis.set(dir, normal, rght);
}
plane::plane(const plane& oth)
  : geom::convex_collider(oth)
  , m_ovmin(oth.m_ovmin)
  , m_ovmax(oth.m_ovmax)
{
}

plane::~plane() {}

math::vec3
plane::surf_normal(const math::vec3& locat)
{
  return normal(); //.rot()*m_normal).normal();
}

geom::aabb
plane::aabound()
{
  math::vec3 min_ = basis.scale() * math::vec3(m_ovmin.x, m_ovmin.y, -1e-2);
  math::vec3 max_ = basis.scale() * math::vec3(m_ovmax.x, m_ovmax.y, 1e-2);

  geom::aabb _aabb = geom::aabb(min_, max_);
  _aabb = _aabb * basis.rot();
  _aabb.translate(basis.pos());
  _aabb.collider = this;
  return _aabb;
}

math::vec3
plane::clossest_point(const math::vec3& p)
{
  math::vec3 p__ = basis.invrot() * (p - basis.pos());
  math::vec3 p__tang = p__ - p__.project(cGLOBAL_VEC_UP);
  math::vec3 min_ = basis.scale() * math::vec3(m_ovmin.x, m_ovmin.y, -1e-2);
  math::vec3 max_ = basis.scale() * math::vec3(m_ovmax.x, m_ovmax.y, 1e-2);

  return basis * math::vec3(math::clamp<float>(p__tang.x, min_.x, max_.x),
                            math::clamp<float>(p__tang.y, min_.y, max_.y),
                            0.0f);
}

bool
plane::is_inside(const math::vec3& point) const
{
  math::vec3 testvec =
    basis.invrot() *
    (point - basis.pos()); // local p//basis.invrot()*(point-basis.pos());
  // if(math::fabsf(testvec.z)> 1e-3) return false;
  math::vec3 min_ = basis.scale() * math::vec3(m_ovmin.x, m_ovmin.y, -1e-2);
  math::vec3 max_ = basis.scale() * math::vec3(m_ovmax.x, m_ovmax.y, 1e-2);
  if (math::fabs(testvec.x) > math::fabs(max_.x - min_.x) * 0.5 ||
      math::fabs(testvec.y) > math::fabs(max_.y - min_.y) * 0.5 ||
      math::fabs(testvec.z) > math::fabs(max_.z - min_.z) * 0.5) {
    return false;
  }

  return true;
}

math::vec3
plane::support(const math::vec3& dir) const
{
  math::vec3 invdir = basis.invrot() * dir; // find support in model space

  // ASSERT(math::fabs(sss.z) < cEPS_E5);

  math::vec3 min_ = basis.scale() * math::vec3(m_ovmin.x, m_ovmin.y, -1e-2);
  math::vec3 max_ = basis.scale() * math::vec3(m_ovmax.x, m_ovmax.y, 1e-2);

  math::vec3 result;
  result.x = (invdir.x > cEPS_E5)   ? max_.x
             : (invdir.x < cEPS_E5) ? min_.x
                                    : 0.0f;
  result.y = (invdir.y > cEPS_E5)   ? max_.y
             : (invdir.y < cEPS_E5) ? min_.y
                                    : 0.0f;
  result.z = 0.0f;

  // fake some depth behind triangle so we have volume
  // if (invdir.dot(cGLOBAL_VEC_UP) < 0.0f) result.z= -1e-4;
  result = basis.rot() * result + basis.pos(); // convert support to world space

  return result;
}

// rays
bool
plane::raycast(const geom::ray& ray,
               const geom::collider* self,
               geom::raycast_res& res)
{
  // set default out values
  res.reset();
  // geom::ray invray= geom::ray(basis.inverse()*ray.o, basis.invrot()*ray.d);
  // math::vec3 norm_= (basis.rot()*m_normal).normal();

  float denom = normal().dot(ray.d);
  float t = -1.0f;
  if (math::fabs(denom) > cEPS_E5) // your favorite epsilon
  {
    // math::vec3 center= basis.pos();
    t = (basis.pos() - ray.o).dot(normal()) / denom;
  }
  if (t < cEPS_E5)
    return false;

  math::vec3 testvec = (ray.o + ray.d * t);
  if (!is_inside(testvec))
    return false;
  /*math::vec3 min_= basis.scale()*math::vec3(m_ovmin.x, m_ovmin.y, 0.0f);
  math::vec3 max_= basis.scale()*math::vec3(m_ovmax.x, m_ovmax.y, 0.0f);
  if(
      math::fabs(testvec.x)> math::fabs(max_.x-min_.x)*0.5
    || math::fabs(testvec.y)> math::fabs(max_.y-min_.y)*0.5
  )
  {
    return false;
  }*/

  res.distance = t;
  res.normal = basis.dir();
  res.coll = this;
  res.mcoll = this;
  return true;
};

}
