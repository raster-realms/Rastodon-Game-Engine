#ifndef ENGINE_GEOM_SPLINE_SPLINE_MATH_H_
#define ENGINE_GEOM_SPLINE_SPLINE_MATH_H_

#include "../../math.h"

namespace geom {
namespace spline {
namespace dmath {

double clamp01(double a);
double clamp(double a, double min, double max);
double lerp(double a, double b, double t);
double inverse_lerp(double a, double b, double t);
void lerp_vec3(const math::vec3& a, const math::vec3& b, double t, math::vec3& target);
int floor_int(double a);
int ceil_int(double a);
double move(double current, double target, double amount);
double absd(double a);

math::vec3 slerp_vec3(const math::vec3& a, const math::vec3& b, float t);
math::vec3 project_on_line(const math::vec3& line_a,
                           const math::vec3& line_b,
                           const math::vec3& point);

} // namespace dmath
} // namespace spline
} // namespace geom

#endif
