#ifndef ENGINE_SCENE_JOINTNODE_H_
#define ENGINE_SCENE_JOINTNODE_H_

#include "../../geom.h"
namespace gl {
class shader_program;
class texture;
}
#include "../../math.h"
#include "../scenenode.h"
#include "./armature_ctl.h"

namespace scene {

class armature_joint_node;
class armature_ctl_instance
{
public:
  armature_ctl_instance(::scene::armature_ctl* ctl = NULL);
  armature_ctl_instance(const armature_ctl_instance& oth);
  virtual ~armature_ctl_instance();
  // armature_joint_node* get_joint_node_by_name(const structs::string&
  // jointName); structs::hashmap<structs::string, ::scene::armature_joint_node*>
  //   flat_joints_map;

  structs::list<math::mat4> joints_transforms;
  structs::list<math::mat4> local_joint_transforms;

  // ::scene::armature_joint_node* root_node;
  ::scene::armature_ctl* armature_ctl;

  void update(float dt, const math::mat4& instTransform = math::cMAT4_IDENTITY);
  void set_local_joint_transform(_size jointIndex, const math::mat4& transf);
  void set_anim_frame(const uint32 starti,
                      const uint32 endi,
                      const float t,
                      _size jointIndex = cNPOS,
                      bool recursive = true,
                      const math::mat4& transf = math::cMAT4_IDENTITY);
  void init_transform_arrays();
  void reset_local_transforms();

  bool ensure_skin_texture(const structs::string& anim_id,
                           int requested_frames);
  bool has_skin_texture() const;
  void set_gpu_anim_params(float frame0, float blend);
  float gpu_anim_frame0() const { return m_gpu_anim_frame0; }
  float gpu_anim_blend() const { return m_gpu_anim_blend; }
  void gpu_anim_frame_clamped(float& out_frame0, float& out_blend) const;
  gl::texture* skin_anim_texture() const { return m_skin_anim_texture; }
  int skin_anim_frame_count() const { return m_skin_anim_frame_count; }
  const structs::string& skin_anim_clip_id() const
  {
    return m_skin_anim_clip_id;
  }
  void bind_skin_texture(gl::shader_program* prog, unsigned int texture_unit);
  // false: drawn from the joints' own transforms, not from the baked clip
  // texture (for a pose no one clip has, such as two clips blended)
  void set_skin_texture_used(bool used) { m_skin_texture_used = used; }
  bool skin_texture_used() const { return m_skin_texture_used; }

  mCLONEABLE(::scene::armature_ctl_instance);

protected:
  void update_armature_joint_transform(_size jointIndex,
                                       const math::mat4& parentTransf,
                                       bool recursive = false);

  gl::texture* m_skin_anim_texture;
  structs::string m_skin_anim_clip_id;
  int m_skin_anim_frame_count;
  int m_skin_tex_layout_version;
  float m_gpu_anim_frame0;
  float m_gpu_anim_blend;
  bool m_skin_texture_used;
};

} // namespace scene

#endif
