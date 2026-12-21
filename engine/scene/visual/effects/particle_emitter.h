#ifndef ENGINE_SCENE_VISUAL_EFFECTS_PARTICLE_EMITTER_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_PARTICLE_EMITTER_H_

#include "../../../data/objects/components.h"
#include "../../../math.h"
#include "../../../structs/string.h"

namespace gl {
class texture;
}

namespace scene {
namespace visual {
namespace effects {

class particle_emitter : public data::component
{
public:
  particle_emitter();
  particle_emitter(const particle_emitter& orig);
  virtual ~particle_emitter();

  mCLONEABLE(::scene::visual::effects::particle_emitter);

  virtual void init();
  virtual void uninit();
  virtual void update(const float dt);
  virtual void paused_update();

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  bool enabled;
  bool use_texture_aspect;
  float spawn_rate;
  float particle_lifetime;
  float spawn_radius;
  math::vec3 velocity;
  float velocity_spread;
  float spin;
  float size;
  // its particles' fall (times g) and air drag (1/s): 0 for smoke and dust
  float fall = 0.0f;
  float air_drag = 0.0f;
  structs::string texture_path;

  void set_texture(const char* path);
  gl::texture* albedo() const;

protected:
  math::vec3 sample_world_pos() const;
  void emit(const float dt);

  float m_spawn_accum;
  gl::texture* m_albedo;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
