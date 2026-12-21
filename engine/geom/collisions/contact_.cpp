#include "./contact.h"
#include "./colliders/collider.h"

namespace geom {


  contact::contact() {}

  //THIS IS NOT NECESSARY, BUT IT WILL BE HERE FOR NOW
  contact::contact(const geom::contact& oth):
      surfa(oth.surfa)
    , surfb(oth.surfb)
    , dra(oth.dra)
    , drb(oth.drb)
    , wra(oth.wra)
    , wrb(oth.wrb)
  {}

  void contact::zero()
  {
    dra= drb= wra= wrb= math::vec3(0.0f, 0.0f, 0.0f);
  }

}