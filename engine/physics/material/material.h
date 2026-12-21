// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_MATERIALS_MATERIAL_H_
#define ENGINE_PHYSICS_MATERIALS_MATERIAL_H_

#include "../../dll.h"
#include "../../math.h"
#include "../../platf.h"

namespace physics {

  class material
  {
  public:
    static ENGINE_DATA _size idCounter;
    material(const float africt= -1.0f, const float arestit= -1.0f);
    material(
        const structs::string& aname
      , const float africt= -1.0f
      , const float arestit= -1.0f
    );

    _size id;
    structs::string name;
    float friction, restitution;

  };

}

#endif