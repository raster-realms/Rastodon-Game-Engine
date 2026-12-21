#include "./debugfrustrum.h"

#include "../../../geom.h"


namespace scene {
namespace visual {
namespace debug {

debug_frustrum* debug_frustrum::m_instance = NULL;
debug_drawable* debug_frustrum::instance() {
  if (debug_frustrum::m_instance == NULL)
    debug_frustrum::m_instance = new debug_frustrum();
  return debug_frustrum::m_instance;
}

void debug_frustrum::update_instance(debug_instance* instance, float fov,
                                     float dnear, float dfar) {
  if (instance == NULL) return;

  float tan_fov_ = math::fast_tan(fov / 2.0 * cDEG2RAD);
  /*
  instance->debug_transforms[0].identity();
  instance->debug_transforms[0].setPos(cGLOBAL_VEC_FORWARD*dnear);
  instance->debug_transforms[0].scale(tan_fov_*dnear);

  instance->debug_transforms[1].identity();
  instance->debug_transforms[1].setPos(cGLOBAL_VEC_FORWARD*dfar);
  instance->debug_transforms[1].scale(tan_fov_*dfar);
  */
}

debug_frustrum::debug_frustrum() : debug_drawable() {
  m_drawCount = 24;
  m_posCount = 8;
  m_indexCount = 24;

  debug_numTransforms = 2;

  const math::vec3 min = math::vec3(-1.0f);
  const math::vec3 max = math::vec3(1.0f);

  m_positions[0] = min;
  m_positions[1] = max;
  m_positions[2] = math::vec3(min.x, max.y, max.z);
  m_positions[3] = math::vec3(max.x, min.y, max.z);
  m_positions[4] = math::vec3(min.x, min.y, max.z);
  m_positions[5] = math::vec3(max.x, max.y, min.z);
  m_positions[6] = math::vec3(min.x, max.y, min.z);
  m_positions[7] = math::vec3(max.x, min.y, min.z);

  m_transformAssoc[0] = m_transformAssoc[3] = m_transformAssoc[4] =
      m_transformAssoc[7] = 0;

  m_transformAssoc[1] = m_transformAssoc[2] = m_transformAssoc[5] =
      m_transformAssoc[6] = 1;

  m_indices[0] = 0;
  m_indices[1] = 6;
  m_indices[2] = 0;
  m_indices[3] = 7;
  m_indices[4] = 6;
  m_indices[5] = 5;
  m_indices[6] = 7;
  m_indices[7] = 5;
  m_indices[8] = 4;
  m_indices[9] = 3;
  m_indices[10] = 4;
  m_indices[11] = 2;
  m_indices[12] = 2;
  m_indices[13] = 1;
  m_indices[14] = 3;
  m_indices[15] = 1;
  m_indices[16] = 0;
  m_indices[17] = 4;
  m_indices[18] = 7;
  m_indices[19] = 3;
  m_indices[20] = 6;
  m_indices[21] = 2;
  m_indices[22] = 5;
  m_indices[23] = 1;
}

const math::vec3* debug_frustrum::positions() const { return &m_positions[0]; }
const float* debug_frustrum::transformAssoc() const {
  return &m_transformAssoc[0];
}
const uint32* debug_frustrum::indices() const { return &m_indices[0]; }

}  // namespace debug
}  // namespace visual
}  // namespace scene