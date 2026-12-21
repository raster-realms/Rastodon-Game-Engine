#ifndef ENGINE_SCENE_VISUAL_EFFECTS_TRAIL_VISUAL_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_TRAIL_VISUAL_H_

#include "../../../dll.h"
#include "../core/drawable.h"

namespace scene {
namespace visual {
namespace effects {

#define TRAIL_NPNTS 8

class trail_visual : public ::scene::visual::drawable
{
public:
  enum vbo_ids
  {
    VBO_CENTRIC = 0,
    VBO_TASS = 1,
    VBO_TOFF = 2,
    VBO_SIZE = 3
  };

  static uint32 nverts;
  static uint32 npnts;

  static trail_visual* instance();

  trail_visual();
  virtual ~trail_visual();

  void init() override;
  void bind() override;
  void unbind() override;
  void uninit() override;
  void render(uint32 matindex) override;

  const material_refs_list& default_material_refs() const override;

  void add_material_ref(const ::scene::visual::material* mat);

protected:
  float bcs_[TRAIL_NPNTS * 2 + 1];
  float transf_assoc_[TRAIL_NPNTS * 2 + 1];
  float tex_offs_[TRAIL_NPNTS * 2 + 1];

  rend::BufferHandle m_vertex_buffers[VBO_SIZE];
  rend::VertexLayoutHandle m_vertex_layout;

  ::scene::visual::material_refs_list m_mat_refs;

  static ENGINE_DATA trail_visual* m_instance;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
