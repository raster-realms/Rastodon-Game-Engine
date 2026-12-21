#include "./armature_ctl_instance.h"

#include "../../data/objects.h"
#include "platforms/gles/common/texture.h"
#include "../visual/debug/functions.h"
#include "./armature_skin_texture.h"
#include <platforms/gles/common/shaders/shaderprogram.h>

namespace scene {

armature_ctl_instance::armature_ctl_instance(::scene::armature_ctl* ctl)
  : armature_ctl(ctl)
  , m_skin_anim_texture(NULL)
  , m_skin_anim_frame_count(0)
  , m_skin_tex_layout_version(0)
  , m_gpu_anim_frame0(0.0f)
  , m_gpu_anim_blend(0.0f)
  , m_skin_texture_used(true)
{
  ASSERT(armature_ctl != NULL);

  reset_local_transforms();
}

armature_ctl_instance::armature_ctl_instance(const armature_ctl_instance& oth)
  : armature_ctl(oth.armature_ctl)
  , m_skin_anim_texture(NULL)
  , m_skin_anim_clip_id(oth.m_skin_anim_clip_id)
  , m_skin_anim_frame_count(0)
  , m_skin_tex_layout_version(0)
  , m_gpu_anim_frame0(oth.m_gpu_anim_frame0)
  , m_gpu_anim_blend(oth.m_gpu_anim_blend)
  , m_skin_texture_used(oth.m_skin_texture_used)
{
  ASSERT(armature_ctl != NULL);

  reset_local_transforms();
}

armature_ctl_instance::~armature_ctl_instance()
{
  release_armature_skin_texture(m_skin_anim_texture);
}

void
armature_ctl_instance::update(float dt, const math::mat4& instTransform)
{
  if (armature_ctl == NULL) {
    return;
  }
  armature_ctl->report_usage();
  // reset the joint transforms array
  if (joints_transforms.size() != armature_ctl->joints.size()) {
    joints_transforms.clear();
    joints_transforms.resize(armature_ctl->joints.size());
  }
  const _size rootJointIndex = armature_ctl->root_joint_index;
  if (rootJointIndex == cNPOS32 ||
      rootJointIndex >= armature_ctl->joints.size()) {
    return;
  }

  math::mat4 mat = instTransform * armature_ctl->local_transform;
  update_armature_joint_transform(rootJointIndex, mat, true);
}

void
armature_ctl_instance::set_local_joint_transform(_size jointIndex,
                                                 const math::mat4& transf)
{
  local_joint_transforms[jointIndex] = transf;
}

void
armature_ctl_instance::set_anim_frame(const uint32 starti,
                                      const uint32 endi,
                                      const float t,
                                      _size jointIndex,
                                      bool recursive,
                                      const math::mat4& transf)
{
  ASSERT(armature_ctl != NULL);
  _size targJointIndex =
    (jointIndex == cNPOS) ? armature_ctl->root_joint_index : jointIndex;

  ::scene::armature_ctl::armature_joint* targetJoint =
    &armature_ctl->joints[targJointIndex];
  if (targetJoint == NULL) {
    return;
  }

  if (jointIndex == cNPOS) {
    m_gpu_anim_frame0 = (float)starti;
    m_gpu_anim_blend = t;
    if (armature_ctl != NULL && !armature_ctl->id.is_empty()) {
      m_skin_anim_clip_id = armature_ctl->id;
    }
  }

  if (targetJoint->animation != NULL) {
    ::scene::animation* anim = targetJoint->animation;
    const _size numFrames = anim->frames.size();
    if (numFrames > 0) {
      uint32 frame0 = starti;
      uint32 frame1 = endi;
      if (frame0 >= numFrames) {
        frame0 = (uint32)numFrames - 1u;
      }
      if (frame1 >= numFrames) {
        frame1 = (uint32)numFrames - 1u;
      }
      anim->compute_transform(
        frame0, frame1, t, local_joint_transforms[targJointIndex]);
    }
  }

  if (recursive) {
    for (int chi = 0; chi < targetJoint->child_joint_indices.size(); ++chi) {
      set_anim_frame(
        starti, endi, t, targetJoint->child_joint_indices[chi], true);
    }
  }
}

void
armature_ctl_instance::update_armature_joint_transform(
  _size jointIndex,
  const math::mat4& parentTransf,
  bool recursive)
{
  ASSERT(armature_ctl != NULL);
  ::scene::armature_ctl::armature_joint* targetJoint =
    &armature_ctl->joints[jointIndex];
  if (targetJoint == NULL) {
    return;
  }

  joints_transforms[jointIndex] =
    parentTransf * local_joint_transforms[jointIndex];

  if (recursive) {
    for (int chi = 0; chi < targetJoint->child_joint_indices.size(); ++chi) {
      update_armature_joint_transform(targetJoint->child_joint_indices[chi],
                                      joints_transforms[jointIndex],
                                      recursive);
    }
  }

  joints_transforms[jointIndex] =
    armature_ctl->bind_shape_matrix *
    (joints_transforms[jointIndex] *
     armature_ctl->joints[jointIndex].inv_bind_transform);
}

void
armature_ctl_instance::init_transform_arrays()
{
  ASSERT(armature_ctl != NULL);
  // reset the joint transforms array
  if (joints_transforms.size() != armature_ctl->joints.size()) {
    joints_transforms.clear();
    joints_transforms.resize(armature_ctl->joints.size());
  }
  // reset the local joints array
  if (local_joint_transforms.size() != armature_ctl->joints.size()) {
    local_joint_transforms.clear();
    local_joint_transforms.resize(armature_ctl->joints.size());
  }
}

void
armature_ctl_instance::reset_local_transforms()
{
  ASSERT(armature_ctl != NULL);
  armature_ctl->finalize_skeleton();
  init_transform_arrays();
  for (int ji = 0; ji < armature_ctl->joints.size(); ++ji) {
    ::scene::armature_ctl::armature_joint* targetJoint =
      &armature_ctl->joints[ji];
    local_joint_transforms[ji] = targetJoint->local_transform;
  }
}

bool
armature_ctl_instance::ensure_skin_texture(const structs::string& anim_id,
                                           int requested_frames)
{
  if (anim_id.is_empty()) {
    return false;
  }
  if (m_skin_anim_texture != NULL && m_skin_anim_clip_id == anim_id &&
      m_skin_anim_frame_count > 0 &&
      m_skin_tex_layout_version == SKIN_TEX_LAYOUT_VERSION) {
    return true;
  }
  m_skin_anim_clip_id = anim_id;
  if (!bake_armature_skin_texture(*this,
                                  anim_id,
                                  requested_frames,
                                  m_skin_anim_texture,
                                  m_skin_anim_frame_count)) {
    m_skin_anim_frame_count = 0;
    m_skin_tex_layout_version = 0;
    return false;
  }
  m_skin_tex_layout_version = SKIN_TEX_LAYOUT_VERSION;
  return true;
}

bool
armature_ctl_instance::has_skin_texture() const
{
  return m_skin_anim_texture != NULL && m_skin_anim_frame_count > 0;
}

void
armature_ctl_instance::set_gpu_anim_params(float frame0, float blend)
{
  m_gpu_anim_frame0 = frame0;
  m_gpu_anim_blend = blend;
}

void
armature_ctl_instance::gpu_anim_frame_clamped(float& out_frame0,
                                              float& out_blend) const
{
  out_frame0 = m_gpu_anim_frame0;
  out_blend = m_gpu_anim_blend;
  if (m_skin_anim_frame_count <= 0) {
    return;
  }
  if (out_frame0 < 0.0f) {
    out_frame0 = 0.0f;
  }
  const float maxFrame0 = (float)math::fmax(0, m_skin_anim_frame_count - 1);
  if (out_frame0 > maxFrame0) {
    out_frame0 = maxFrame0;
    out_blend = 0.0f;
  }
  if (m_skin_anim_frame_count > 1 &&
      out_frame0 > (float)(m_skin_anim_frame_count - 2)) {
    out_frame0 = (float)(m_skin_anim_frame_count - 2);
    out_blend = 0.0f;
  }
}

void
armature_ctl_instance::bind_skin_texture(gl::shader_program* prog,
                                         unsigned int texture_unit)
{
  if (prog == NULL || m_skin_anim_texture == NULL) {
    return;
  }
  prog->use();
  m_skin_anim_texture->bind(texture_unit);
  gl::shader::uniform1i(prog->get_uniform_locat("jointAnimTex"), (int)texture_unit);
  gl::shader::uniform1f(prog->get_uniform_locat("skinAnimFrameCount"), (float)m_skin_anim_frame_count);
  gl::shader::uniform1i(prog->get_uniform_locat("useJointAnimTex"), 1);
}

} // namespace scene