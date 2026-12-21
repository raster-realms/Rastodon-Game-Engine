#ifndef ENGINE_DATA_OBJECTS_ANIMATABLE_TARGETS_H_
#define ENGINE_DATA_OBJECTS_ANIMATABLE_TARGETS_H_

#include "../../ext.h"
#include "./enums.h"
#include "./structs.h"

namespace scene {
class animation;
class armature_ctl_instance;
}  // namespace scene

namespace data {

class game_object;

struct animatable_target {
  game_object* owner_object;
  ::scene::armature_ctl_instance* armature_instance;
  uint32 joint_index;

  animatable_target();

  bool is_valid() const;
  ::scene::animation* find_animation_by_id(const structs::string& anim_id) const;

  void set_anim_frame(uint32 starti, uint32 endi, float t) const;
  void set_anim_time(float time) const;
};

animatable_target animatable_target_from_query(const object_query_result& query);

structs::list<animatable_target> resolve_animatable_targets(
    game_object* query_root,
    const structs::string& target_query_string,
    _size max_num_items = 0);

}  // namespace data

#endif
