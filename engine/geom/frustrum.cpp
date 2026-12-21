#include "./frustrum.h"

namespace geom {

  frustrum::frustrum()
  {
    planes_[0]= planes_[1]=
    planes_[2]= planes_[3]=
    planes_[4]= planes_[5]= math::vec4();
  }
  frustrum::frustrum(const frustrum& oth):
    r(oth.r)
  {
    planes_[0]= oth.planes_[0]; planes_[1]= oth.planes_[1]; planes_[2]= oth.planes_[2];
    planes_[3]= oth.planes_[3]; planes_[4]= oth.planes_[4]; planes_[5]= oth.planes_[5];
  }

  
  //This algo here is my creation, and is not mathematically validated
  geom::frustrum frustrum::transf_(const math::basis& bas, bool mult) const
  {
    geom::frustrum res_;
    for(int i= 0; i< 6; i++)
    {
      math::vec3 n = planes_[i].xyz();//.normal();
      float d = planes_[i].w;
      math::vec3 norm__= n;
      math::basis bas2_= bas;
      bas2_.set_pos(cVEC_ZERO);

      norm__= (mult)? norm__*bas2_: norm__/bas2_;

      res_.planes_[i].xyz()= norm__;
      res_.planes_[i].w= d*(norm__.length()/n.length());//pos__.length();///n.length();
    }
    return res_;
  }

  geom::frustrum frustrum::operator * (const math::basis& bas) const
  {
    return transf_(bas, true);
  }
  geom::frustrum frustrum::operator / (const math::basis& bas) const
  {
    return transf_(bas, false);
  }

  void frustrum::recomputePlanes(const math::mat4& m)
  {
    //m is view-projection matrix
		planes_[0]= math::vec4(m.e00+m.e30, m.e01+m.e31, m.e02+m.e32, m.e03+m.e33);//left
    planes_[1]= math::vec4(m.e30-m.e00, m.e31-m.e01, m.e32-m.e02, m.e33-m.e03);//right
    planes_[2]= math::vec4(m.e30-m.e10, m.e31-m.e11, m.e32-m.e12, m.e33-m.e13);//top
    planes_[3]= math::vec4(m.e10+m.e30, m.e11+m.e31, m.e12+m.e32, m.e13+m.e33);//bottom
    planes_[4]= math::vec4(m.e20+m.e30, m.e21+m.e31, m.e22+m.e32, m.e23+m.e33);//near
    planes_[5]= math::vec4(m.e30-m.e20, m.e31-m.e21, m.e32-m.e22, m.e33-m.e23);//far
	}


}