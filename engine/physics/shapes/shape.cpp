// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./shape.h"

#include "../objects/body.h"

namespace physics {

  _size shape::idCounter= 0;

  shape::shape(shape_type atyp, physics::material* amat):
      id(shape::idCounter++)
    , type(atyp)
    , material(amat)
    , body(NULL)
    , boundingSphereRadius(0.0f)
    , collisionResponse(true)
    , collisionFilterGroup(1)
    , collisionFilterMask(-1)
  {}

  shape::~shape() {}
}