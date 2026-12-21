#include "../../macros.h"
#include "../../math.h"

#include "../collisions/arbiter/arbiter.h"
#include "../collisions/colliders/collider.h"
#include "../ray.h"

#include "./aabb.h"

namespace geom {

aabb::aabb()
  : treeNode(NULL)
  , collider(NULL)
  , m_vmin(math::vec3(-1))
  , m_vmax(math::vec3(1))
{}
aabb::aabb(const math::vec3& vMin, const math::vec3& vMax)
  : treeNode(NULL)
  , collider(NULL)
  , m_vmin(vMin)
  , m_vmax(vMax)
{
  reorder();
}
aabb::aabb(const aabb& orig)
  : treeNode(NULL)
  , collider(orig.collider)
  , m_vmin(orig.vmin())
  , m_vmax(orig.vmax())
{
  reorder();
}

aabb::~aabb() {}

const math::vec3
aabb::vmin() const
{
  return m_vmin;
}
const math::vec3
aabb::vmax() const
{
  return m_vmax;
}

const math::vec3
aabb::operator[](uint32 index) const
{
  ASSERT(index >= 0 && index <= 7);

  switch (index) {
    case 0:
      return m_vmin;
    case 1:
      return m_vmax;
    case 2:
      return math::vec3(m_vmin.x, m_vmax.y, m_vmax.z);
    case 3:
      return math::vec3(m_vmax.x, m_vmin.y, m_vmax.z);
    case 4:
      return math::vec3(m_vmin.x, m_vmin.y, m_vmax.z);
    case 5:
      return math::vec3(m_vmax.x, m_vmax.y, m_vmin.z);
    case 6:
      return math::vec3(m_vmin.x, m_vmax.y, m_vmin.z);
    case 7:
      return math::vec3(m_vmax.x, m_vmin.y, m_vmin.z);
  }
  return m_vmin;
}

geom::aabb
aabb::operator+(const geom::aabb& aabb) const
{
  geom::aabb res;
  res.m_vmin.x = (m_vmin.x < aabb.m_vmin.x) ? m_vmin.x : aabb.m_vmin.x;
  res.m_vmin.y = (m_vmin.y < aabb.m_vmin.y) ? m_vmin.y : aabb.m_vmin.y;
  res.m_vmin.z = (m_vmin.z < aabb.m_vmin.z) ? m_vmin.z : aabb.m_vmin.z;
  res.m_vmax.x = (m_vmax.x > aabb.m_vmax.x) ? m_vmax.x : aabb.m_vmax.x;
  res.m_vmax.y = (m_vmax.y > aabb.m_vmax.y) ? m_vmax.y : aabb.m_vmax.y;
  res.m_vmax.z = (m_vmax.z > aabb.m_vmax.z) ? m_vmax.z : aabb.m_vmax.z;
  return res;
}

geom::aabb
aabb::operator+(const math::vec3& v) const
{
  geom::aabb res(m_vmin, m_vmax);
  res.m_vmin.x = (res.m_vmin.x < v.x) ? res.m_vmin.x : v.x;
  res.m_vmin.y = (res.m_vmin.y < v.y) ? res.m_vmin.y : v.y;
  res.m_vmin.z = (res.m_vmin.z < v.z) ? res.m_vmin.z : v.z;
  res.m_vmax.x = (res.m_vmax.x > v.x) ? res.m_vmax.x : v.x;
  res.m_vmax.y = (res.m_vmax.y > v.y) ? res.m_vmax.y : v.y;
  res.m_vmax.z = (res.m_vmax.z > v.z) ? res.m_vmax.z : v.z;
  return res;
}

geom::aabb
aabb::operator-(const geom::aabb& aabb) const
{
  geom::aabb res;
  res.m_vmin.x = (m_vmin.x > aabb.m_vmin.x) ? m_vmin.x : aabb.m_vmin.x;
  res.m_vmin.y = (m_vmin.y > aabb.m_vmin.y) ? m_vmin.y : aabb.m_vmin.y;
  res.m_vmin.z = (m_vmin.z > aabb.m_vmin.z) ? m_vmin.z : aabb.m_vmin.z;
  res.m_vmax.x = (m_vmax.x < aabb.m_vmax.x) ? m_vmax.x : aabb.m_vmax.x;
  res.m_vmax.y = (m_vmax.y < aabb.m_vmax.y) ? m_vmax.y : aabb.m_vmax.y;
  res.m_vmax.z = (m_vmax.z < aabb.m_vmax.z) ? m_vmax.z : aabb.m_vmax.z;
  return res;
}

geom::aabb
aabb::operator*(const math::mat4& m) const
{
  geom::aabb res((*this)[0], (*this)[0]);
  for (int i = 0; i < 8; i++) {
    math::vec4 v = m * math::vec4((*this)[i], 1.0f);
    math::vec3 ii = v.xyz() / v.w;
    res = res + ii;
  }
  res.reorder();
  return res;
}

geom::aabb
aabb::operator*(const math::mat3& m) const
{
  geom::aabb res((*this)[0], (*this)[0]);
  for (int i = 0; i < 8; i++) {
    math::vec3 v = m * math::vec3((*this)[i]);
    res = res + v;
  }
  res.reorder();
  return res;
}

geom::aabb
aabb::operator*(const math::quat& q) const
{
  geom::aabb res((*this)[0], (*this)[0]); // m_vmin, m_vmax);
  for (int i = 0; i < 8; i++) {
    math::vec3 v = q * (*this)[i];
    res = res + v;
  }
  res.reorder();
  return res;
}

void
aabb::reorder()
{
  math::vec3 temp_ = m_vmin;
  if (m_vmin > m_vmax) {
    m_vmin = m_vmax;
    m_vmax = temp_;
  }
}

void
aabb::expand(const math::vec3& v)
{
  m_vmin -= v;
  m_vmax += v;
}
void
aabb::translate(const math::vec3& offset)
{
  m_vmin += offset;
  m_vmax += offset;
}
void
aabb::scale(const math::vec3& scale)
{
  m_vmin.x *= scale.x;
  m_vmin.y *= scale.y;
  m_vmin.z *= scale.z;

  m_vmax.x *= scale.x;
  m_vmax.y *= scale.y;
  m_vmax.z *= scale.z;
}

bool
aabb::is_inside(const math::vec3& point) const
{
  return point.x >= m_vmin.x && point.x <= m_vmax.x && point.y >= m_vmin.y &&
         point.y <= m_vmax.y && point.z >= m_vmin.z && point.z <= m_vmax.z;
}

bool
aabb::intersects(const geom::aabb& oth) const
{
  return collisions::arbiter::intersects(*this, oth);
}

const geom::aabb
aabb::intersection2D(const geom::aabb& aabb) const
{

  geom::aabb res = geom::aabb(math::vec3(0.0f), math::vec3(0.0f));

  if (m_vmax.x < aabb.m_vmin.x || m_vmin.x > aabb.m_vmax.x)
    return res;
  if (m_vmax.y < aabb.m_vmin.y || m_vmin.y > aabb.m_vmax.y)
    return res;
  res.m_vmax.x = (m_vmax.x < aabb.m_vmax.x) ? m_vmax.x : aabb.m_vmax.x;
  res.m_vmax.y = (m_vmax.y < aabb.m_vmax.y) ? m_vmax.y : aabb.m_vmax.y;
  res.m_vmin.x = (m_vmin.x > aabb.m_vmin.x) ? m_vmin.x : aabb.m_vmin.x;
  res.m_vmin.y = (m_vmin.y > aabb.m_vmin.y) ? m_vmin.y : aabb.m_vmin.y;
  return res;
}

const math::vec3
aabb::closest_point(const math::vec3& p) const
{
  return math::vec3(math::clamp(p.x, m_vmin.x, m_vmax.x),
                    math::clamp(p.y, m_vmin.y, m_vmax.y),
                    math::clamp(p.z, m_vmin.z, m_vmax.z));
}

// rays
bool
aabb::intersects(const geom::ray& ray,
                 float& outLength,
                 math::vec3& outNormal) const
{
  float t0 = cEPS_E5; // 0.0f;
  float t1 = cINF;

  const float bias = cEPS_E5;
  for (int i = 0; i < 3; ++i) {
    // math::vec3 invRayDir = ray.d
    float near_t;
    //= (min - r.origin) * invRayDir;
    near_t = (m_vmin[i] - ray.o[i]) / (ray.d[i] + bias);

    float far_t;
    far_t = (m_vmax[i] - ray.o[i]) / (ray.d[i] + bias);
    //= (max - r.origin) * invRayDir;

    if (near_t > far_t) {
      float temp_ = near_t;
      near_t = far_t;
      far_t = temp_;
    }
    t0 = near_t > t0 ? near_t : t0;
    t1 = far_t < t1 ? far_t : t1;

    if (t0 > t1)
      return false;
  }
  outLength = (t0 < t1) ? t0 : t1;

  // compute normal
  math::vec3 surfNormal = (ray.o + ray.d * outLength) - center();
  double skinBias = 1.0f + cEPS_E4;
  outNormal = -math::vec3((int)((surfNormal.x * skinBias) / half_length().x),
                          (int)((surfNormal.y * skinBias) / half_length().y),
                          (int)((surfNormal.z * skinBias) / half_length().z));

  return true;
}

}