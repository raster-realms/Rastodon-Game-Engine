// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_MATERIALS_CONTACTMATERIAL_H_
#define ENGINE_PHYSICS_MATERIALS_CONTACTMATERIAL_H_

#include "./material.h"

namespace physics {

  //Defines what happens when two materials meet.
  class contact_material: public material
  {
  public:
    contact_material(
        const material* m1= NULL
      , const material* m2= NULL
      , const float frict= 0.3f
      , const float restit= 0.3f
    );

    const material* materials[2];
    float contactEquationStiffness, contactEquationRelaxation;
    float frictionEquationStiffness, frictionEquationRelaxation;
  };

}

#endif