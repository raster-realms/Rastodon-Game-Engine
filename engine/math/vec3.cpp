#include "./vec3.h"

#include "./basis.h"

namespace math {

  vec3 vec3::operator * (const basis &bas) const { return bas*(*this); }
  vec3 vec3::operator / (const basis &bas) const
  {
    return bas.scale().inverse()*(bas.invrot()*((*this)-bas.pos()));
  }

  void vec2_basis(const math::vec3 norm, math::vec3& t1, math::vec3& t2)
  {
    math::vec3 tang1_, tang2_;
    if(norm.x> 0.577357)
    {
      tang1_= math::vec3(norm.y, -norm.x, 0.0f);
    }
    else
    {
      tang1_= math::vec3(0.0f, norm.z, -norm.y);
    }
    tang1_= tang1_.normal();
    tang2_= tang1_.cross(norm);

    //ASSERT(tang1_.dot(tang2_)< 0.01 && tang1_.dot(norm)< 0.01 && tang2_.dot(norm)< 0.01);
    t1= tang1_;
    t2= tang2_;
  }

}