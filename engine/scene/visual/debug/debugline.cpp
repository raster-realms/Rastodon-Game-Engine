#include "./debugline.h"

namespace scene {
namespace visual {
namespace debug {

debug_line* debug_line::m_instance = NULL;
debug_drawable*
debug_line::instance()
{
  if (debug_line::m_instance == NULL) {
    debug_line::m_instance = new debug_line();
  }
  return debug_line::m_instance;
}

void
debug_line::update_instance(debug_instance* instance,
                            const math::vec3& pa,
                            const math::vec3& pb)
{
  if (instance == NULL) {
    return;
  }

  ::scene::visual::drawable_instance::datactx* data = instance->dataobj();
  if (data == NULL) {
    return;
  }

  data->m_clip.xyz() = pa;
  data->m_params.xyz() = pb;
  data->m_clip.w = 1.0f;
  data->m_params.w = 1.0f;
}

debug_line::debug_line()
  : debug_drawable()
{
  debug_numTransforms = 2;

  m_drawCount = 2;
  m_posCount = 2;
  m_indexCount = 2;

  m_positions[0] = math::vec3(0.0f);
  m_positions[1] = math::vec3(0.0f);

  m_transformAssoc[0] = 0;
  m_transformAssoc[1] = 1;

  m_indices[0] = 0;
  m_indices[1] = 1;
}

const math::vec3*
debug_line::positions() const
{
  return &m_positions[0];
}
const float*
debug_line::transformAssoc() const
{
  return &m_transformAssoc[0];
}
const uint32*
debug_line::indices() const
{
  return &m_indices[0];
}

} // namespace debug
} // namespace visual
} // namespace scene
