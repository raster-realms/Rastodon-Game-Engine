#ifndef ENGINE_SCENE_VISUAL_DEBUG_DEBUG_DRAWABLE_H_
#define ENGINE_SCENE_VISUAL_DEBUG_DEBUG_DRAWABLE_H_

#include "../../../dll.h"
#include <engine/rend/types.h>

#include "../../../gl.h"
#include "../../../math.h"

#include "../core/drawable.h"
#include "../core/drawable_instance.h"
#include "./enums.h"

namespace scene {
namespace visual {
namespace debug {

class debug_drawable : public ::scene::visual::drawable
{
public:
  static debug_drawable* get_drawable(const debug_type type);

  static ENGINE_DATA int LINE_WIDTH;
  static ENGINE_DATA int LINE_STYLE; // TODO: make enum
  static math::vec4 LINE_COLOR;

  debug_drawable(); // const structs::string& name);
  virtual ~debug_drawable();

  virtual void init();

  virtual void bind();
  virtual void unbind();
  virtual void uninit();

  virtual void render(uint32 matindex);
  // virtual void render_instanced(uint32 matindex, _size num_instances);

  // virtual bool bindInstance(::scene::visual::drawable_instance* objectInstance,
  // ::scene::visual::material* mat); virtual bool
  // buildInstance(::scene::visual::drawable_instance* objectInstance);

  const virtual math::vec3* positions() const = 0;
  const virtual float* transformAssoc() const = 0;
  const virtual uint32* indices() const = 0;

  inline uint32 num_transforms() { return debug_numTransforms; }

  const ::scene::visual::material_refs_list& default_material_refs()
    const override;

  void add_material_ref(const ::scene::visual::material* mat);

protected:
  uint32 debug_numTransforms;

  rend::BufferHandle m_vertexArrayBuffers[3]; // vertices, transform i and indices
  rend::VertexLayoutHandle m_vertexArrayObject;

  uint32 m_drawCount;
  uint32 m_posCount;
  uint32 m_indexCount;

  ::scene::visual::material_refs_list m_mat_refs;
};

}
}
}
#endif