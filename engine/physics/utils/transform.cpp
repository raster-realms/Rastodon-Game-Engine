// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./transform.h"

namespace physics {

  math::vec3 transform::pointToLocalFrame(
      const math::vec3& apos
    , const math::quat& aquat
    , const math::vec3& awpos
    , math::vec3* result
  )
  {
    static math::quat tmpQuat;
    //TODO: remove result shit
    math::vec3 res_;

    res_= awpos- apos;
    tmpQuat= aquat.conjugate();
    res_= tmpQuat*res_;

    if(result!= NULL)
    {
      result->x= res_.x;
      result->y= res_.y;
      result->z= res_.z;
    }

    return res_;
  }

  math::vec3 transform::pointToWorldFrame(
      const math::vec3& apos
    , const math::quat& aquat
    , const math::vec3& alpos
    , math::vec3* result
  )
  {
    //TODO: remove result shit
    math::vec3 res_;
    res_= aquat*alpos;
    res_= res_+ apos;

    if(result!= NULL)
    {
      result->x= res_.x;
      result->y= res_.y;
      result->z= res_.z;
    }

    return res_;
  }

  math::vec3 transform::vectorToWorldFrame(
      const math::quat& aquat
    , const math::vec3& alvec
    , math::vec3* result
  )
  {
    //TODO: remove result shit
    math::vec3 res_= aquat*alvec;

    if(result!= NULL)
    {
      result->x= res_.x;
      result->y= res_.y;
      result->z= res_.z;
    }
    return res_;
  };

  math::vec3 transform::vectorToLocalFrame(
      const math::vec3& apos
    , const math::quat& aquat
    , const math::vec3& awvec
    , math::vec3* result
  )
  {
    //TODO: remove result shit
    math::vec3 res_;
    math::quat quat__= aquat;
    quat__.w *= -1;
    res_= quat__*awvec;
    quat__.w *= -1;

    if(result!= NULL)
    {
      result->x= res_.x;
      result->y= res_.y;
      result->z= res_.z;
    }

    return res_;
  }

  transform::transform(const math::vec3& apos, const math::quat& aquat):
      position(apos)
    , quaternion(aquat)
  {}

  //Get a global point in local transform coordinates
  math::vec3 transform::pointToLocal(const math::vec3& awpos, math::vec3* result)
  {
    return transform::pointToLocalFrame(position, quaternion, awpos, result);
  }

  math::vec3 transform::pointToWorld(const math::vec3& alpos, math::vec3* result)
  {
    return transform::pointToWorldFrame(position, quaternion, alpos, result);
  }

  math::vec3 transform::vectorToWorldFrame(const math::vec3& alvec, math::vec3* result)
  {
    //TODO: remove result shit
    math::vec3 res_= quaternion*alvec;

    if(result!= NULL)
    {
      result->x= res_.x;
      result->y= res_.y;
      result->z= res_.z;
    }

    return res_;
  }
}