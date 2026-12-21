#ifndef ENGINE_SCENE_VISUAL_EFFECTS_TRAIL_INSTANCE_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_TRAIL_INSTANCE_H_

#include "../core/drawable_instance.h"
#include "./trail_visual.h"

namespace scene {
namespace visual {
namespace effects {

class trail_instance : public ::scene::visual::drawable_instance
{
public:
  trail_instance();
  trail_instance(::scene::visual::drawlist& drwlist);
  trail_instance(const trail_instance& orig);
  virtual ~trail_instance();

  void update(const float dt) override;
  void on_instance_draw(::scene::visual::material* mat) override;

  mCLONEABLE(trail_instance);

  math::mat4 transf[TRAIL_NPNTS];
  uint32 n_points;
  float alpha;
  float width;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
