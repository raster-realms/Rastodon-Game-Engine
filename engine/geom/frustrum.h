#ifndef ENGINE_GEOM_FRUSTRUM_H_
#define ENGINE_GEOM_FRUSTRUM_H_

#include "../math.h"

namespace geom {

  class frustrum {
  public:
    frustrum();
    frustrum(const frustrum& oth);

    float r;
    math::vec4 planes_[6];

  //private:
    void recomputePlanes(const math::mat4& m);

    geom::frustrum operator * (const math::basis& bas) const;
    geom::frustrum operator / (const math::basis& bas) const;
  private:
    geom::frustrum transf_(const math::basis& bas, bool mult) const;
  };

}
#endif