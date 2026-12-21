#ifndef ENGINE_GEOM_COLLRES_H_
#define ENGINE_GEOM_COLLRES_H_

#include "../../../math.h"
#include "../../../platf.h"

namespace geom {

class collider;
class collision_result {
 public:
  collision_result()
      : this_coll(NULL),
        oth_coll(NULL),
        this_micro_coll(NULL),
        oth_micro_coll(NULL),
        penetration(0.0f),
        normal(cVEC_ZERO),
        tangent(cVEC_ZERO),
        pos(cVEC_ZERO) {}
  collision_result(const collision_result& oth)
      : this_coll(oth.this_coll),
        oth_coll(oth.oth_coll),
        this_micro_coll(oth.this_micro_coll),
        oth_micro_coll(oth.oth_micro_coll),
        penetration(oth.penetration),
        normal(oth.normal),
        tangent(oth.tangent),
        pos(oth.pos) {}
  virtual ~collision_result() {}

  geom::collider* this_coll;
  geom::collider* oth_coll;
  geom::collider* this_micro_coll;
  geom::collider* oth_micro_coll;

  float penetration;
  math::vec3 pos;
  math::vec3 normal;
  math::vec3 tangent;
};

}  // namespace geom

#endif