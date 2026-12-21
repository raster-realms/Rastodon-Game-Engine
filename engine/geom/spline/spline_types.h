#ifndef ENGINE_GEOM_SPLINE_SPLINE_TYPES_H_
#define ENGINE_GEOM_SPLINE_SPLINE_TYPES_H_

#include "../../ext.h"
#include "../../math.h"

namespace geom {
namespace spline {

enum class HandleType : uint32
{
  SMOOTH_MIRRORED = 0,
  BROKEN = 1,
  SMOOTH_FREE = 2,
};

enum class CurveType : uint32
{
  CATMULL_ROM = 0,
  B_SPLINE = 1,
  BEZIER = 2,
  LINEAR = 3,
};

enum class Direction : int32
{
  DIR_FORWARD = 1,
  DIR_BACKWARD = -1,
};

struct spline_point
{
  static spline_point lerp(const spline_point& a,
                           const spline_point& b,
                           float t);

  spline_point();
  spline_point(const math::vec3& p);
  spline_point(const math::vec3& p, const math::vec3& t);

  void set_position(const math::vec3& pos);
  void set_tangent_position(const math::vec3& pos);
  void set_tangent2_position(const math::vec3& pos);

  math::vec3 position;
  math::vec3 tangent;
  math::vec3 tangent2;
  math::vec3 normal;
  math::vec4 color;
  float size;
  HandleType handle_type;
};

struct spline_sample
{
  static void lerp(const spline_sample& a,
                   const spline_sample& b,
                   double t,
                   spline_sample& target);
  static void lerp(const spline_sample& a,
                   const spline_sample& b,
                   float t,
                   spline_sample& target);

  spline_sample();

  void fast_copy(const spline_sample& sample);

  math::vec3 position;
  math::vec3 up;
  math::vec3 forward;
  math::vec4 color;
  float size;
  double percent;
};

} // namespace spline
} // namespace geom

#endif
