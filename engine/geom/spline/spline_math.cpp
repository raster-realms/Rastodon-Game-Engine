#include "./spline_math.h"

#include "../../math/functions.h"

namespace geom {
namespace spline {
namespace dmath {

double
clamp01(double a)
{
  if (a > 1.0) {
    return 1.0;
  }
  if (a < 0.0) {
    return 0.0;
  }
  return a;
}

double
clamp(double a, double min, double max)
{
  if (a > max) {
    return max;
  }
  if (a < min) {
    return min;
  }
  return a;
}

double
lerp(double a, double b, double t)
{
  t = clamp01(t);
  return a + (b - a) * t;
}

double
inverse_lerp(double a, double b, double t)
{
  if (a == b) {
    return 0.0;
  }
  return clamp01((t - a) / (b - a));
}

void
lerp_vec3(const math::vec3& a, const math::vec3& b, double t, math::vec3& target)
{
  t = clamp01(t);
  const math::vec3 delta = b - a;
  target.x = (float)(a.x + delta.x * t);
  target.y = (float)(a.y + delta.y * t);
  target.z = (float)(a.z + delta.z * t);
}

int
floor_int(double a)
{
  return (int)floor(a);
}

int
ceil_int(double a)
{
  return (int)ceil(a);
}

double
move(double current, double target, double amount)
{
  if (target > current) {
    current += amount;
    if (current > target) {
      return target;
    }
  } else {
    current -= amount;
    if (current < target) {
      return target;
    }
  }
  return current;
}

double
absd(double a)
{
  if (a < 0.0) {
    return -a;
  }
  return a;
}

math::vec3
slerp_vec3(const math::vec3& a, const math::vec3& b, float t)
{
  math::vec3 na = a.normal();
  math::vec3 nb = b.normal();
  float d = na.dot(nb);
  d = math::fmax(-1.0f, math::fmin(1.0f, d));
  if (d > 0.9995f) {
    return na.lerp(nb, t).normal();
  }
  const float theta = acosf(d) * t;
  const math::vec3 rel = (nb - na * d).normal();
  return na * cosf(theta) + rel * sinf(theta);
}

math::vec3
project_on_line(const math::vec3& line_a,
                const math::vec3& line_b,
                const math::vec3& point)
{
  const math::vec3 line = line_b - line_a;
  const float len2 = line.length2();
  if (len2 < 1e-12f) {
    return line_a;
  }
  // clamped to the segment, as Dreamteck's ProjectOnLine
  float t = (point - line_a).dot(line) / len2;
  t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
  return line_a + line * t;
}

} // namespace dmath
} // namespace spline
} // namespace geom
