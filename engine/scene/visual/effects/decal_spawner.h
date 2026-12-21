#ifndef ENGINE_SCENE_VISUAL_EFFECTS_DECAL_SPAWNER_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_DECAL_SPAWNER_H_

#include "../../../data/objects/components.h"
#include "../../../structs/string.h"

namespace gl {
class texture;
}

namespace scene {
namespace visual {
namespace effects {

class decal_spawner : public data::component
{
public:
  decal_spawner();
  decal_spawner(const decal_spawner& orig);
  virtual ~decal_spawner();

  mCLONEABLE(::scene::visual::effects::decal_spawner);

  virtual void init();
  virtual void uninit();
  virtual void update(const float dt);
  virtual void paused_update();

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  bool enabled;
  bool use_texture_aspect;
  float size;
  float range;
  float lifetime;
  float spawn_interval;
  structs::string texture_path;

  void set_texture(const char* path);
  gl::texture* albedo() const;
  bool try_spawn_decal();

protected:
  math::vec3 sample_world_pos() const;

  float m_spawn_accum;
  gl::texture* m_albedo;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
