/*
#ifndef ENGINE_SCENE_EMITTER_H_
#define ENGINE_SCENE_EMITTER_H_

#include "../../math.h"

#include "../visual/core/drawableinstance.h"

namespace scene {

// turn this into a component, and then the lights can derive from that!

class emitter
{
public:
  emitter(::scene::visual::drawable_instance* volumevis,
          const math::vec3& ecenter = math::vec3(0.0f),
          const float escale = 1.0f,
          const float epower = 1.0f);
  virtual ~emitter();

  // ::scene::visual::DRAWABLE&
  ::scene::visual::drawable_instance* m_volumeVisual;
  float m_scale, m_power;
  math::vec3 m_center;
};

}

#endif
*/