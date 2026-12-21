#include "./debugtriangle.h"

namespace scene {
namespace visual {
namespace debug {

debug_triangle* debug_triangle::m_instance = NULL;
debug_drawable* debug_triangle::instance() {
  if (debug_triangle::m_instance == NULL)
    debug_triangle::m_instance = new debug_triangle();
  return debug_triangle::m_instance;
}

void debug_triangle::update_instance(debug_instance* instance,
                                     const math::vec3& pa, const math::vec3& pb,
                                     const math::vec3& pc) {
  if (instance == NULL) return;
}

debug_triangle::debug_triangle() : debug_drawable() {
  debug_numTransforms = 3;

  m_drawCount = 6;
  m_posCount = 3;
  m_indexCount = 6;

  m_positions[0] = math::vec3(0.0f, 0.0f, 0.0f);
  m_positions[1] = math::vec3(0.0f, 0.0f, 0.0f);
  m_positions[2] = math::vec3(0.0f, 0.0f, 0.0f);

  m_transformAssoc[0] = 0;
  m_transformAssoc[1] = 1;
  m_transformAssoc[2] = 2;

  m_indices[0] = 0;
  m_indices[1] = 1;
  m_indices[2] = 1;
  m_indices[3] = 2;
  m_indices[4] = 2;
  m_indices[5] = 0;
}

const math::vec3* debug_triangle::positions() const { return &m_positions[0]; }
const float* debug_triangle::transformAssoc() const {
  return &m_transformAssoc[0];
}
const uint32* debug_triangle::indices() const { return &m_indices[0]; }

}  // namespace debug
}  // namespace visual
}  // namespace scene