#ifndef ENGINE_SCENE_VISUAL_DEBUG_DEBUGBOX_H_
#define ENGINE_SCENE_VISUAL_DEBUG_DEBUGBOX_H_

#include "../../../dll.h"
#include "../../../math.h"

#include "../core/drawable.h"
#include "../core/drawable_instance.h"

#include "./debugdrawable.h"

namespace scene {
namespace visual {
namespace debug {

class debug_box : public ::scene::visual::debug::debug_drawable
{
public:
  debug_box();

  static debug_drawable* instance();

  const virtual math::vec3* positions() const;
  const virtual float* transformAssoc() const;
  const virtual uint32* indices() const;

private:
  static ENGINE_DATA debug_box* m_instance;

  math::vec3 m_positions[8];
  float m_transformAssoc[8];
  uint32 m_indices[24];
};

}
}
}
#endif