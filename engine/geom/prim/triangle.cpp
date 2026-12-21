#include "./triangle.h"

namespace geom {

math::vec3
triangle::closest_point(const math::vec3& p) const
{
  const math::vec3 ab = b - a, ac = c - a, ap = p - a;
  const float d1 = ab.dot(ap), d2 = ac.dot(ap);
  if (d1 <= 0.0f && d2 <= 0.0f) {
    return a;
  }
  const math::vec3 bp = p - b;
  const float d3 = ab.dot(bp), d4 = ac.dot(bp);
  if (d3 >= 0.0f && d4 <= d3) {
    return b;
  }
  const float vc = d1 * d4 - d3 * d2;
  if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
    return a + ab * (d1 / (d1 - d3));
  }
  const math::vec3 cp = p - c;
  const float d5 = ab.dot(cp), d6 = ac.dot(cp);
  if (d6 >= 0.0f && d5 <= d6) {
    return c;
  }
  const float vb = d5 * d2 - d1 * d6;
  if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
    return a + ac * (d2 / (d2 - d6));
  }
  const float va = d3 * d6 - d5 * d4;
  if (va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f) {
    return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
  }
  const float sum = 1.0f / (va + vb + vc);
  return a + ab * (vb * sum) + ac * (vc * sum);
}

bool
triangle::barycentric(const math::vec3& p, float& u, float& v, float& w) const
{
  const math::vec3 v0 = b - a, v1 = c - a, v2 = p - a;
  const float d00 = v0.dot(v0);
  const float d01 = v0.dot(v1);
  const float d11 = v1.dot(v1);
  const float d20 = v2.dot(v0);
  const float d21 = v2.dot(v1);
  const float denom = d00 * d11 - d01 * d01;
  if (math::fabs(denom) < 1e-14f) {
    return false;
  }
  v = (d11 * d20 - d01 * d21) / denom;
  w = (d00 * d21 - d01 * d20) / denom;
  u = 1.0f - v - w;
  return true;
}

bool
triangle::raycast(const math::vec3& origin,
                  const math::vec3& dir,
                  float& distance) const
{
  const math::vec3 ab = b - a, ac = c - a;
  const math::vec3 p = dir.cross(ac);
  const float det = ab.dot(p);
  if (det <= 1e-12f) {
    return false;
  }
  const math::vec3 t = origin - a;
  const float u = t.dot(p);
  if (u < 0.0f || u > det) {
    return false;
  }
  const math::vec3 q = t.cross(ab);
  const float v = dir.dot(q);
  if (v < 0.0f || u + v > det) {
    return false;
  }
  distance = ac.dot(q) / det;
  return true;
}

} // namespace geom
