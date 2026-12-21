#ifndef ENGINE_GEOM_CONTACT_H_
#define ENGINE_GEOM_CONTACT_H_

#include "../../math.h"
#include "../../platf.h"

namespace geom {

  class collider;
  class contact
  {
    public:
      contact();
      contact(const geom::contact& oth);

      math::basis surfa;
      math::basis surfb;

      math::vec3 dra;
      math::vec3 drb;

      math::vec3 wra;//world space
      math::vec3 wrb;//world space

      void zero();
  };

  typedef structs::list<contact> contact_list;

}

#endif