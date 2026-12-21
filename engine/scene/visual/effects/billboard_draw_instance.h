#ifndef ENGINE_SCENE_VISUAL_EFFECTS_BILLBOARD_DRAW_INSTANCE_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_BILLBOARD_DRAW_INSTANCE_H_

#include "../core/drawable_instance.h"

namespace scene {
namespace visual {
namespace effects {

class billboard_draw_instance : public drawable_instance
{
public:
  billboard_draw_instance();
  billboard_draw_instance(::scene::visual::drawlist& drwlist);
  billboard_draw_instance(const billboard_draw_instance& orig);
  virtual ~billboard_draw_instance();

  void update(const float dt) override;
  void on_instance_draw(::scene::visual::material* mat) override;

  mCLONEABLE(billboard_draw_instance);
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
