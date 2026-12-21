#include <engine/rend/rend.h>

#include "./debugpoint.h"

namespace scene {
namespace visual {
namespace debug {

debug_point* debug_point::m_instance = NULL;
debug_drawable* debug_point::instance() {
  if (debug_point::m_instance == NULL)
    debug_point::m_instance = new debug_point();
  return debug_point::m_instance;
}

void debug_point::update_instance(debug_instance* instance,
                                  const math::vec3& pnt) {
  if (instance == NULL) return;

  ::scene::visual::drawable_instance::datactx* data = instance->dataobj();
  if (data == NULL) {
    return;
  }

  data->m_clip.xyz() = pnt;
  data->m_clip.w = 1.0f;
  // instance->debug_transforms[0].identity();
  // instance->debug_transforms[0].setPos(pnt);
}

debug_point::debug_point() : debug_drawable() {
  debug_numTransforms = 1;

  m_drawCount = 1;
  m_posCount = 1;
  m_indexCount = 1;

  m_positions[0] = math::vec3(0.0f);

  m_transformAssoc[0] = 0;

  m_indices[0] = 0;
}

const math::vec3* debug_point::positions() const { return &m_positions[0]; }
const float* debug_point::transformAssoc() const {
  return &m_transformAssoc[0];
}
const uint32* debug_point::indices() const { return &m_indices[0]; }

void debug_point::render(uint32 matindex) {
  (void)matindex;
  rend::context()->draw_elements(
    rend::primitive_type::PRIM_POINTS,
    (int32)m_drawCount,
    rend::index_type::INDEXTYPE_UINT32,
    (void*)0);
}

/*void debug_point::draw_instance(::scene::visual::DRAWABLEOBJECT* obj, uint32
matindex, ::scene::visual::material* mat)
{
  DRAWABLE::draw_instance(obj, matindex, mat);
  ASSERT(m_state == DRAWABLE::STATE_BOUND);
  glDrawElements(GL_POINTS, m_drawCount, GL_UNSIGNED_INT,
(void*)(0*sizeof(GLuint)));
}*/

}  // namespace debug
}  // namespace visual
}  // namespace scene