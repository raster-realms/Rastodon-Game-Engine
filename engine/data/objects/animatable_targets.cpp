#include "./animatable_targets.h"

#include "./object.h"

#include "../../scene.h"
#include "../../scene/animations/animation.h"
#include "../../scene/armature/armature_ctl.h"
#include "../../scene/armature/armature_ctl_instance.h"
#include "../../scene/visual/meshes/meshinstance.h"

namespace data {

animatable_target::animatable_target()
  : owner_object(NULL)
  , armature_instance(NULL)
  , joint_index(cNPOS32)
{
}

bool
animatable_target::is_valid() const
{
  return armature_instance != NULL && armature_instance->armature_ctl != NULL;
}

::scene::animation*
animatable_target::find_animation_by_id(const structs::string& anim_id) const
{
  if (!is_valid() || anim_id.is_empty()) {
    return NULL;
  }
  ::scene::armature_ctl* ctl = armature_instance->armature_ctl;
  for (uint32 ji = 0; ji < ctl->joints.size(); ++ji) {
    ::scene::animation* anim = ctl->joints[ji].animation;
    if (anim != NULL && anim->id == anim_id) {
      if (joint_index == cNPOS32 || joint_index == ji) {
        return anim;
      }
    }
  }
  return NULL;
}

static ::scene::armature_ctl::armature_joint*
joint_for_target(const animatable_target& target)
{
  if (!target.is_valid()) {
    return NULL;
  }
  if (target.joint_index == cNPOS32) {
    if (target.armature_instance->armature_ctl->root_joint_index == cNPOS32) {
      return NULL;
    }
    return &target.armature_instance->armature_ctl->joints
        [target.armature_instance->armature_ctl->root_joint_index];
  }
  if (target.joint_index >= target.armature_instance->armature_ctl->joints.size()) {
    return NULL;
  }
  return &target.armature_instance->armature_ctl->joints[target.joint_index];
}

void
animatable_target::set_anim_frame(uint32 starti, uint32 endi, float t) const
{
  if (!is_valid()) {
    return;
  }
  const bool recursive = joint_index == cNPOS32;
  armature_instance->set_anim_frame(
      starti, endi, t, joint_index, recursive);
}

void
animatable_target::set_anim_time(float time) const
{
  ::scene::armature_ctl::armature_joint* joint_obj = joint_for_target(*this);
  ::scene::animation* anim =
      joint_obj != NULL ? joint_obj->animation : NULL;
  if (anim == NULL || anim->num_keyframes() == 0) {
    return;
  }
  math::mat4 transf;
  anim->compute_transform(time, transf);
  if (!is_valid()) {
    return;
  }
  const _size joint_i =
      joint_index == cNPOS32
          ? armature_instance->armature_ctl->root_joint_index
          : joint_index;
  if (joint_i == cNPOS32 || joint_i >= armature_instance->local_joint_transforms.size()) {
    return;
  }
  armature_instance->set_local_joint_transform(joint_i, transf);
}

animatable_target
animatable_target_from_query(const object_query_result& query)
{
  animatable_target target;
  target.owner_object = query.object_ptr;
  target.armature_instance = query.armature_instance_ptr;
  if (query.query_type == object_query_type::OBJQUERY_ARMATURE_JOINT) {
    target.joint_index = query.armature_joint_index;
  } else {
    target.joint_index = cNPOS32;
  }
  return target;
}

static bool
try_add_mesh_armature_target(game_object* owner,
                             structs::list<animatable_target>& out)
{
  if (owner == NULL) {
    return false;
  }
  ::scene::visual::drawable_instance* draw_inst = owner->drawable_inst().ref();
  if (draw_inst == NULL) {
    return false;
  }
  ::scene::visual::mesh_instance* mesh_inst =
      mDYN_CAST(::scene::visual::mesh_instance*, draw_inst);
  if (mesh_inst == NULL) {
    return false;
  }
  ::scene::armature_ctl_instance* ctl_inst =
      mesh_inst->armature_ctl_instance.ref();
  if (ctl_inst == NULL) {
    return false;
  }
  animatable_target target;
  target.owner_object = owner;
  target.armature_instance = ctl_inst;
  target.joint_index = cNPOS32;
  out.push_back(target);
  return true;
}

structs::list<animatable_target>
resolve_animatable_targets(game_object* query_root,
                           const structs::string& target_query_string,
                           _size max_num_items)
{
  structs::list<animatable_target> targets;
  if (query_root == NULL || target_query_string.is_empty()) {
    return targets;
  }

  const object_query_results_list query_results =
      query_root->query_objects(target_query_string, max_num_items);

  for (int qi = 0; qi < query_results.size(); ++qi) {
    const object_query_result& query = query_results[qi];
    if (!query.is_successful) {
      continue;
    }

    if (query.query_type == object_query_type::OBJQUERY_ARMATURE ||
        query.query_type == object_query_type::OBJQUERY_ARMATURE_JOINT) {
      if (query.armature_instance_ptr != NULL) {
        targets.push_back(animatable_target_from_query(query));
      }
      continue;
    }

    if (query.query_type == object_query_type::OBJQUERY_OBJONLY &&
        query.object_ptr != NULL) {
      try_add_mesh_armature_target(query.object_ptr, targets);
    }
  }

  return targets;
}

}  // namespace data
