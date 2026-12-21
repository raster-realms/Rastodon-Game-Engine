#ifndef ENGINE_GEOM_ABOX_H_
#define ENGINE_GEOM_ABOX_H_

#include "../../ext.h"
#include "../../math.h"

namespace geom {

  class aBOX
  {
  public:
    virtual const math::vec3 vmin() const =0;
    virtual const math::vec3 vmax() const =0;

    const math::vec3 center() const { return (vmin() + vmax())*0.5f; }
    const math::vec3 length() const { return vmax() - vmin(); }
    const math::vec3 half_length() const { return (vmax() - vmin())*0.5f; }
    const float volume() const { math::vec3 len= length(); return len.x*len.y*len.z; }
    
    virtual void translate(const math::vec3& offset)=0;
    virtual const math::vec3 operator [] (uint32 index) const=0;
  };

}
#endif