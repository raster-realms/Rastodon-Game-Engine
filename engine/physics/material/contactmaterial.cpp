// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./contactmaterial.h"

namespace physics {

  contact_material::contact_material(
      const material* m1
    , const material* m2
    , const float frict
    , const float restit
  ):
      material(frict, restit)//friction, restitution
    , contactEquationStiffness(1e7)
    , contactEquationRelaxation(3)
    , frictionEquationStiffness(1e7)
    , frictionEquationRelaxation(3)
  {
    materials[0]= m1; materials[1]= m2;
  }

  //contact_material.idCounter = 0; Could potentially cause issues! Different than material.idCounter ???
}