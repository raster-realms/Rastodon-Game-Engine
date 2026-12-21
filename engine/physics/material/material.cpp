// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./material.h"

namespace physics {

  _size material::idCounter=0;

  material::material(
      const structs::string& aname
    , const float africt
    , const float arestit
  ):
      id(material::idCounter++)
    , name(aname)
    , friction(africt)
    , restitution(arestit)
  {}

  material::material(const float africt, const float arestit):
      id(material::idCounter++)
    , friction(africt)
    , restitution(arestit)
  {}

}