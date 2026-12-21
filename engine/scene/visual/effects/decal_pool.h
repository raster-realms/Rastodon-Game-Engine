#ifndef ENGINE_SCENE_VISUAL_EFFECTS_DECAL_POOL_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_DECAL_POOL_H_

#include "../../../math.h"

namespace gl {
class texture;
}

namespace scene {
class scene;
namespace visual {
class drawlist;
namespace effects {

class decal_instance;

#define MAX_DECAL_POOL 4096

class decal_pool
{
public:
  static decal_pool& get();

  void init();
  void uninit();
  void ensure(scene* scene);
  void reset_scene(scene* scene);

  bool spawn(const math::basis& basis, float lifetime, gl::texture* albedo);
  // strength: opacity; fadeTime: see decal_instance::fade_time; uv: texture
  // scale (across, along) and offset
  bool spawn(const math::basis& basis,
             float lifetime,
             gl::texture* albedo,
             float strength,
             float fadeTime,
             const math::vec4& uv);
  void clear_active();
  void update(const float dt);

  // a decal that stays where it is put until released (spawn never reuses
  // its slot): a slot index, -1 if none is free
  int spawn_pinned(const math::basis& basis, gl::texture* albedo, float strength, const math::vec4& uv);
  void move_pinned(int slot, const math::basis& basis, float strength);
  void release_pinned(int slot);

protected:
  decal_pool();
  ~decal_pool();

  void clear_slots();

  decal_instance* m_slots[MAX_DECAL_POOL];
  scene* m_scene;
  drawlist* m_drawlist;
  int m_cursor;
  bool m_inited;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
