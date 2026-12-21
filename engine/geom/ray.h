#ifndef ENGINE_GEOM_RAY_H_
#define ENGINE_GEOM_RAY_H_

#include "../math.h"

namespace geom{

  class ray
  {
  public:
    ray():
      o(math::vec3(0.0f, 0.0f, 0.0f)),
      d(math::vec3(1.0f, 0.0f, 0.0f))
    {}
    ray(
      const math::vec3& origin,
      const math::vec3& dir
    ):
      o(origin),
      d(dir.normal())
    {}

    inline ray operator * (const math::basis &bas) const
    {
      ray res_;
      math::basis bas_= bas;
      bas_.set_pos(cVEC_ZERO);
      res_.o= o*bas;
      res_.d= d*bas_;
      return res_;
    }
    inline ray operator / (const math::basis &bas) const
    {
      ray res_;
      math::basis bas_= bas;
      bas_.set_pos(cVEC_ZERO);
      res_.o= o/bas;
      res_.d= d/bas_;
      return res_;
    }

    math::vec3 o;//origin
    math::vec3 d;//direction
  };

}
#endif
