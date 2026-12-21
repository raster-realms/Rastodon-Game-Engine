#ifndef ENGINE_SCENE_VISUAL_MESHINSTANCE_H_
#define ENGINE_SCENE_VISUAL_MESHINSTANCE_H_

#include <GL/glew.h>

#include "../core/drawable_instance.h"
#include "../../../data/memstore/memstore_resource.h"
#include "./mesh.h"

namespace gl {
class shader_program;
}

namespace scene {
namespace visual {

class mesh_instance : public ::scene::visual::drawable_instance
{
public:
  mesh_instance();
  mesh_instance(const data::mesh_ref& meshRes);
  mesh_instance(::scene::visual::mesh& mesh);
  mesh_instance(::scene::visual::drawlist* drawlst);
  mesh_instance(const mesh_instance& orig);
  virtual ~mesh_instance();

  data::mesh_ref mesh_res;
  ::scene::visual::mesh* get_mesh() const;

  mCLONEABLE(::scene::visual::mesh_instance);

  void on_instance_draw(::scene::visual::material* mat) override;

  virtual void update(const float dt);
  virtual void paused_update();

  sp<::scene::armature_ctl_instance> armature_ctl_instance;

private:
  bool shader_supports_gpu_skin(gl::shader_program* prog) const;
  void try_bake_gpu_skin_texture(gl::shader_program* prog);
  void upload_gpu_skin_uniforms(gl::shader_program* prog);
  void upload_cpu_skin_uniforms(::scene::visual::material* mat,
                                gl::shader_program* prog);
  void advance_skin_anim_preview(const float dt);

  float m_skin_anim_t;
  uint32 m_skin_anim_endfi;
};

} // namespace visual
} // namespace scene
#endif
