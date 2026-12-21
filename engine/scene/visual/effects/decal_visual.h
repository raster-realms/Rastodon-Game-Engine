#ifndef ENGINE_SCENE_VISUAL_EFFECTS_DECAL_VISUAL_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_DECAL_VISUAL_H_

#include "../../../dll.h"
#include "../core/drawable.h"

namespace scene {
namespace visual {
namespace effects {

class decal_visual : public ::scene::visual::drawable
{
public:
  static decal_visual* instance();

  decal_visual();
  virtual ~decal_visual();

  void init() override;
  void bind() override;
  void unbind() override;
  void uninit() override;
  void render(uint32 matindex) override;

  const material_refs_list& default_material_refs() const override;
  void add_material_ref(const ::scene::visual::material* mat);

protected:
  rend::VertexLayoutHandle m_vertex_layout;
  rend::BufferHandle m_vertex_buffers[3];

  ::scene::visual::material_refs_list m_mat_refs;

  static ENGINE_DATA decal_visual* m_instance;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
