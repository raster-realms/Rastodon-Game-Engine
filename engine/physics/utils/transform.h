// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_UTILS_TRANSFORM_H_
#define ENGINE_PHYSICS_UTILS_TRANSFORM_H_

#include "../../math.h"
#include "../../platf.h"

namespace physics {

  //TODO: Use math::basis instead of this class

  //transform
  class transform
  {
  public:

    static math::vec3 pointToLocalFrame(
        const math::vec3& apos
      , const math::quat& aquat
      , const math::vec3& awpos
      , math::vec3* result= NULL
    );

    static math::vec3 pointToWorldFrame(
        const math::vec3& apos
      , const math::quat& aquat
      , const math::vec3& alpos
      , math::vec3* result= NULL
    );
    static math::vec3 vectorToLocalFrame(
        const math::vec3& apos
      , const math::quat& aquat
      , const math::vec3& awvec
      , math::vec3* result= NULL
    );
    static math::vec3 vectorToWorldFrame(
        const math::quat& aquat
      , const math::vec3& alvec
      , math::vec3* result= NULL
    );

    transform(const math::vec3& apos, const math::quat& aquat);

    math::vec3 pointToLocal(const math::vec3& awpos, math::vec3* result= NULL);
    math::vec3 pointToWorld(const math::vec3& alpos, math::vec3* result= NULL);
    math::vec3 vectorToWorldFrame(const math::vec3& alvec, math::vec3* result= NULL);

    math::vec3 position;
    math::quat quaternion;
  };

}

#endif