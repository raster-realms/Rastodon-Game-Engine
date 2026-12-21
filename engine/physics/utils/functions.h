#ifndef ENGINE_PHYSICS_UTILS_FUNCTIONS_H_
#define ENGINE_PHYSICS_UTILS_FUNCTIONS_H_

#include "../../math.h"
#include "../../platf.h"

namespace physics {

  inline bool almostEquals(const math::vec3& v1, const math::vec3& v2, float precision= 1e-6)
  {
    if(
         math::fabsf(v1.x - v2.x)> precision
      || math::fabsf(v1.y - v2.y)> precision
      || math::fabsf(v1.z - v2.z)> precision
    ) { return false; }
    return true;
  }

}
#endif