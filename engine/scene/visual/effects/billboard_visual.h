#ifndef ENGINE_SCENE_VISUAL_EFFECTS_BILLBOARD_VISUAL_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_BILLBOARD_VISUAL_H_

#include "../../../dll.h"
#include "../core/drawable.h"
#include "./billboard_pool.h"

namespace scene {
namespace visual {
namespace effects {

class billboard_visual : public ::scene::visual::drawable
{
public:
  static billboard_visual* instance();

  billboard_visual();
  virtual ~billboard_visual();

  void init() override;
  void bind() override;
  void unbind() override;
  void uninit() override;
  void render(uint32 matindex) override;
  void render_instanced(uint32 matindex, _size num_instances) override;

  const material_refs_list& default_material_refs() const override;
  void add_material_ref(const ::scene::visual::material* mat);

  _size curr_num_billboards;

protected:
  rend::VertexLayoutHandle m_vertex_layout;
  rend::BufferHandle m_vertex_buffers[2];
  ::scene::visual::material_refs_list m_mat_refs;
  static ENGINE_DATA billboard_visual* m_instance;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
