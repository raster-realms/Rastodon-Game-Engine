#ifndef ENGINE_SCENE_VISUAL_EFFECTS_PARTICLE_EMITTER_INSTANCE_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_PARTICLE_EMITTER_INSTANCE_H_

#include "../core/drawable_instance.h"

namespace scene {
namespace visual {
namespace effects {

class particle_emitter_instance : public ::scene::visual::drawable_instance
{
public:
  particle_emitter_instance();
  particle_emitter_instance(::scene::visual::drawlist& drwlist);
  particle_emitter_instance(const particle_emitter_instance& orig);
  virtual ~particle_emitter_instance();

  void update(const float dt) override;
  void on_instance_draw(::scene::visual::material* mat) override;

  mCLONEABLE(particle_emitter_instance);
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
