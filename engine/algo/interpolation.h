#ifndef ENGINE_ALGO_INTERPOLATION_H_
#define ENGINE_ALGO_INTERPOLATION_H_

#include "../ext.h"
#include "../math.h"

namespace algo {

inline math::vec3
interp_Catmull_Rom(const math::vec3& p0,
                   const math::vec3& p1,
                   const math::vec3& p2,
                   const math::vec3& p3,
                   float u)
{
  math::vec3 point;
  point = (p0 * (-1.0f) + p1 * 3.0f - p2 * 3.0f + p3) * (u * u * u / 2.0f);
  point += (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * (u * u / 2.0f);
  point += (p0 * (-1.0f) + p2) * (u / 2.0f);
  point += p1;
  return point;
}

}
#endif