#ifndef ENGINE_SCENE_VISUAL_DEBUG_DEBUGTRIANGLE_H_
#define ENGINE_SCENE_VISUAL_DEBUG_DEBUGTRIANGLE_H_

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

class debug_triangle : public debug_drawable
{
public:
  static debug_drawable* instance();
  static void update_instance(debug_instance* instance,
                              const math::vec3& pa,
                              const math::vec3& pb,
                              const math::vec3& pc);

  debug_triangle();

  const virtual math::vec3* positions() const;
  const virtual float* transformAssoc() const;
  const virtual uint32* indices() const;

private:
  static ENGINE_DATA debug_triangle* m_instance;

  math::vec3 m_positions[3];
  float m_transformAssoc[3];
  uint32 m_indices[6];
};

}
}
}
#endif