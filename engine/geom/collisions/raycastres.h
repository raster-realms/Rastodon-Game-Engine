#ifndef ENGINE_GEOM_RAYCASTRES_H_
#define ENGINE_GEOM_RAYCASTRES_H_

#include "../../math.h"
#include "../../platf.h"

#include "../ray.h"

namespace geom {

  class collider;
  class raycast_res
  {
    public:
      raycast_res()
      {
        reset();
      }
      virtual ~raycast_res() {}

      geom::ray* ray;

      //intersected collider
      geom::collider* coll;

      //intersected micro collider - often the root collider - triangle or other convex body
      geom::collider* mcoll;

      // of a mesh_collider, see there; -1: something else was hit
      int triangle;

      float distance;//distance to intersect point from origin
      math::vec3 normal;//normal at intersect point

      void reset(){
        coll= NULL;
        mcoll= NULL;
        triangle= -1;
        distance= cFLOAT_LARGEST;
        ray= NULL;
        normal= math::vec3(0.0f);
      }
  };

}

#endif