#ifndef ENGINE_SCENE_VISUAL_DEBUG_DEBUGFRUSTRUM_H_
#define ENGINE_SCENE_VISUAL_DEBUG_DEBUGFRUSTRUM_H_

#include "../../../dll.h"
#include "../../../math.h"

#include "../core/drawable.h"
#include "../core/drawable_instance.h"

#include "./debugdrawable.h"
#include "./debuginstance.h"

namespace scene {
namespace visual {
namespace debug {

class debug_frustrum : public debug_drawable
{
public:
  static debug_drawable* instance();
  static void update_instance(debug_instance* instance,
                              float fov,
                              float dnear,
                              float dfar);

  debug_frustrum();

  const virtual math::vec3* positions() const;
  const virtual float* transformAssoc() const;
  const virtual uint32* indices() const;

private:
  static ENGINE_DATA debug_frustrum* m_instance;

  math::vec3 m_positions[8];
  float m_transformAssoc[8];
  uint32 m_indices[24];
};

}
}
}
#endif