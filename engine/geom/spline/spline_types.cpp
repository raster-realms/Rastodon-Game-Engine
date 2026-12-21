#include "./spline_types.h"

#include "./spline_math.h"

namespace geom {
namespace spline {

spline_point::spline_point()
  : position(cVEC_ZERO)
  , tangent(cVEC_ZERO)
  , tangent2(cVEC_ZERO)
  , normal(0.0f, 1.0f, 0.0f)
  , color(cCOLOR_WHITE)
  , size(1.0f)
  , handle_type(HandleType::SMOOTH_MIRRORED)
{
  tangent2 = position + (position - tangent);
}

spline_point::spline_point(const math::vec3& p)
  : position(p)
  , tangent(p)
  , tangent2(p)
  , normal(0.0f, 1.0f, 0.0f)
  , color(cCOLOR_WHITE)
  , size(1.0f)
  , handle_type(HandleType::SMOOTH_MIRRORED)
{
  tangent2 = position + (position - tangent);
}

spline_point::spline_point(const math::vec3& p, const math::vec3& t)
  : position(p)
  , tangent(t)
  , tangent2(p + (p - t))
  , normal(0.0f, 1.0f, 0.0f)
  , color(cCOLOR_WHITE)
  , size(1.0f)
  , handle_type(HandleType::SMOOTH_MIRRORED)
{}

void
spline_point::set_position(const math::vec3& pos)
{
  tangent -= position - pos;
  tangent2 -= position - pos;
  position = pos;
}

void
spline_point::set_tangent_position(const math::vec3& pos)
{
  tangent = pos;
  if (handle_type == HandleType::SMOOTH_MIRRORED) {
    tangent2 = position + (position - tangent);
  } else if (handle_type == HandleType::SMOOTH_FREE) {
    const math::vec3 dir = (position - tangent).normal();
    tangent2 = position + dir * (tangent2 - position).length();
  }
}

void
spline_point::set_tangent2_position(const math::vec3& pos)
{
  tangent2 = pos;
  if (handle_type == HandleType::SMOOTH_MIRRORED) {
    tangent = position + (position - tangent2);
  } else if (handle_type == HandleType::SMOOTH_FREE) {
    const math::vec3 dir = (position - tangent2).normal();
    tangent = position + dir * (tangent - position).length();
  }
}

static void
get_interpolated_tangents(const spline_point& a,
                          const spline_point& b,
                          float t,
                          spline_point& target)
{
  const math::vec3 p0_1 = a.position.lerp(a.tangent2, t);
  const math::vec3 p1_2 = a.tangent2.lerp(b.tangent, t);
  const math::vec3 p2_3 = b.tangent.lerp(b.position, t);
  const math::vec3 p01_12 = p0_1.lerp(p1_2, t);
  const math::vec3 p12_23 = p1_2.lerp(p2_3, t);
  target.tangent = p01_12;
  target.tangent2 = p12_23;
}

spline_point
spline_point::lerp(const spline_point& a, const spline_point& b, float t)
{
  spline_point result = a;
  if (a.handle_type == HandleType::BROKEN || b.handle_type == HandleType::BROKEN) {
    result.handle_type = HandleType::BROKEN;
  } else if (a.handle_type == HandleType::SMOOTH_FREE ||
             b.handle_type == HandleType::SMOOTH_FREE) {
    result.handle_type = HandleType::SMOOTH_FREE;
  } else {
    result.handle_type = HandleType::SMOOTH_MIRRORED;
  }
  result.position = a.position.lerp(b.position, t);
  get_interpolated_tangents(a, b, t, result);
  result.color = a.color.lerp(b.color, t);
  result.size = a.size + (b.size - a.size) * t;
  result.normal = dmath::slerp_vec3(a.normal, b.normal, t);
  return result;
}

spline_sample::spline_sample()
  : position(cVEC_ZERO)
  , up(0.0f, 1.0f, 0.0f)
  , forward(0.0f, 0.0f, 1.0f)
  , color(cCOLOR_WHITE)
  , size(1.0f)
  , percent(0.0)
{}

void
spline_sample::fast_copy(const spline_sample& sample)
{
  position = sample.position;
  up = sample.up;
  forward = sample.forward;
  color = sample.color;
  size = sample.size;
  percent = sample.percent;
}

void
spline_sample::lerp(const spline_sample& a,
                    const spline_sample& b,
                    double t,
                    spline_sample& target)
{
  const float ft = (float)t;
  dmath::lerp_vec3(a.position, b.position, t, target.position);
  target.forward = dmath::slerp_vec3(a.forward, b.forward, ft);
  target.up = dmath::slerp_vec3(a.up, b.up, ft);
  target.color = a.color.lerp(b.color, ft);
  target.size = a.size + (b.size - a.size) * ft;
  target.percent = dmath::lerp(a.percent, b.percent, t);
}

void
spline_sample::lerp(const spline_sample& a,
                    const spline_sample& b,
                    float t,
                    spline_sample& target)
{
  dmath::lerp_vec3(a.position, b.position, t, target.position);
  target.forward = dmath::slerp_vec3(a.forward, b.forward, t);
  target.up = dmath::slerp_vec3(a.up, b.up, t);
  target.color = a.color.lerp(b.color, t);
  target.size = a.size + (b.size - a.size) * t;
  target.percent = dmath::lerp(a.percent, b.percent, t);
}

} // namespace spline
} // namespace geom
