#ifndef ENGINE_SCENE_VISUAL_DEBUG_DEBUGEMPTY_H_
#define ENGINE_SCENE_VISUAL_DEBUG_DEBUGEMPTY_H_

#include "../../../dll.h"
#include "../../../ext.h"
#include "../../../math.h"

#include "../core/drawable.h"
#include "../core/drawable_instance.h"

#include "./debugdrawable.h"

namespace scene {
namespace visual {
namespace debug {

class debug_empty : public debug_drawable
{
public:
  debug_empty();
  /*virtual bool bindInstance(
      ::scene::visual::drawable_instance* objectInstance
    , ::scene::visual::material* mat
  );*/

  static debug_drawable* instance();

  const virtual math::vec3* positions() const;
  const virtual float* transformAssoc() const;
  const virtual uint32* indices() const;

  virtual void render(uint32 matindex);

private:
  static ENGINE_DATA debug_empty* m_instance;
  math::vec3 m_positions[4];
  float m_transformAssoc[4];
  uint32 m_indices[6];
};

}
}
}
#endif