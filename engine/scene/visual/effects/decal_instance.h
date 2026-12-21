#ifndef ENGINE_SCENE_VISUAL_EFFECTS_DECAL_INSTANCE_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_DECAL_INSTANCE_H_

#include "../core/drawable_instance.h"

namespace gl {
class texture;
}

namespace scene {
namespace visual {
namespace effects {

class decal_instance : public drawable_instance
{
public:
  decal_instance();
  decal_instance(::scene::visual::drawlist& drwlist);
  decal_instance(const decal_instance& orig);
  virtual ~decal_instance();

  void update(const float dt) override;
  void on_instance_draw(::scene::visual::material* mat) override;

  void set_world_basis(const math::basis& basis);

  float alpha;    // life left, 1 -> 0
  float lifetime; // seconds
  gl::texture* albedo;
  float strength;  // opacity at full life
  float fade_time; // > 0: hold, then fade over the last fade_time seconds;
                   // 0: fade over the whole life
  math::vec4 uv;   // texture scale (x across, y along) and offset (z, w)
  bool pinned = false; // stays (no fading) until released; moved by the game
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
