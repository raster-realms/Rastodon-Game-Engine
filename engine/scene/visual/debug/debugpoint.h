#ifndef ENGINE_SCENE_VISUAL_DEBUG_DEBUGPOINT_H_
#define ENGINE_SCENE_VISUAL_DEBUG_DEBUGPOINT_H_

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

class debug_point : public debug_drawable
{
public:
  static debug_drawable* instance();
  static void update_instance(debug_instance* instance, const math::vec3& pnt);

  debug_point();

  virtual void render(uint32 matindex);

  const virtual math::vec3* positions() const;
  const virtual float* transformAssoc() const;
  const virtual uint32* indices() const;

  // virtual void draw_instance(::scene::visual::DRAWABLEOBJECT* obj, uint32
  // matindex, ::scene::visual::material* mat);

private:
  static ENGINE_DATA debug_point* m_instance;

  math::vec3 m_positions[1];
  float m_transformAssoc[1];
  uint32 m_indices[1];
};

}
}
}
#endif