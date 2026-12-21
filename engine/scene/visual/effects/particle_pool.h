#ifndef ENGINE_SCENE_VISUAL_EFFECTS_PARTICLE_POOL_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_PARTICLE_POOL_H_

#include "../../../math.h"

namespace gl {
class texture;
class shader;
}

namespace scene {
namespace visual {
namespace effects {

#define PARTICLE_TEX_W 64
#define PARTICLE_TEX_H 64
#define MAX_PARTICLE_POOL (PARTICLE_TEX_W * PARTICLE_TEX_H)
// textures the pool's particles can use at once (each particle keeps its own)
#define PARTICLE_ALBEDO_SLOTS 8

class particle_pool
{
public:
  static particle_pool& get();

  void init();
  void uninit();
  bool ready() const;

  void begin_frame();
  void spawn(const math::vec3& pos,
             const math::vec3& vel,
             float lifetime,
             float rot,
             float spin,
             float halfSizeX,
             float halfSizeY,
             int albedoSlot = 0,
             float fall = 0.0f,
             float airDrag = 0.0f);
  // slot of a texture for spawn (1..PARTICLE_ALBEDO_SLOTS), registering it on
  // first use; 0 for no texture. When the table is full, unused slots (no
  // live particle) are recycled.
  int albedo_slot(gl::texture* tex);
  void simulate();
  void bind_draw(gl::shader* shader);

  gl::texture* poslife_tex() const;
  gl::texture* velrot_tex() const;
  gl::texture* extra_tex() const;

  math::vec3 gravity;

protected:
  particle_pool();
  ~particle_pool();

  void ensure_gpu();
  void clear_cpu();
  void upload_state();

  gl::texture* m_poslife;
  gl::texture* m_velrot;
  gl::texture* m_extra;
  gl::texture* m_albedos[PARTICLE_ALBEDO_SLOTS];

  math::vec4 m_pl[MAX_PARTICLE_POOL];
  math::vec4 m_vr[MAX_PARTICLE_POOL];
  math::vec4 m_ex[MAX_PARTICLE_POOL];
  // each particle's own fall (times g) and air drag (1/s): bits thrown and
  // falling; zero for smoke and dust (the pool's gravity only)
  math::vec2 m_fall[MAX_PARTICLE_POOL];
  int m_cursor;
  bool m_inited;
  bool m_dirty;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
