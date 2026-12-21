#ifndef ENGINE_SCENE_VISUAL_DEBUG_DEBUGLINE_H_
#define ENGINE_SCENE_VISUAL_DEBUG_DEBUGLINE_H_

#include "../../../dll.h"
#include "../../../geom.h"
#include "../../../math.h"

#include "../core/drawable.h"
#include "../core/drawable_instance.h"

#include "./debugdrawable.h"
#include "./debuginstance.h"

namespace scene {
namespace visual {
namespace debug {

class debug_line : public debug_drawable
{
public:
  static debug_drawable* instance();
  static void update_instance(debug_instance* instance,
                              const math::vec3& pa,
                              const math::vec3& pb);

  debug_line();

  const virtual math::vec3* positions() const;
  const virtual float* transformAssoc() const;
  const virtual uint32* indices() const;

private:
  static ENGINE_DATA debug_line* m_instance;

  math::vec3 m_positions[2];
  float m_transformAssoc[2];
  uint32 m_indices[2];
};

} // namespace debug
} // namespace visual
} // namespace scene
#endif
