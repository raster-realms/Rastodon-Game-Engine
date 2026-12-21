#ifndef ENGINE_SCENE_VISUAL_BILLBOARD_H_
#define ENGINE_SCENE_VISUAL_BILLBOARD_H_

#include "../../../structs/string.h"
#include "./meshinstance.h"

namespace gl {
class texture;
}

namespace scene {
namespace visual {

class billboard : public ::scene::visual::mesh_instance
{
public:
  enum billboard_type
  {
    BILLBOARDTYPE_FACING,
    BILLBOARDTYPE_XY
  };

  static int shader_mode_for(billboard_type type);
  static billboard_type type_from_int(int mode);
  static billboard_type type_from_json_mode(const char* modeStr);

  billboard();
  billboard(const billboard& orig);
  virtual ~billboard();

  virtual void init();
  virtual void uninit();
  virtual void update(const float dt);
  virtual void paused_update();
  virtual void update_basis();
  void on_property_changed(bool silent) override;

  bool enabled;
  bool use_texture_aspect;
  billboard_type type;
  float size;
  structs::string texture_path;

  void set_texture(const char* path);
  void set_size(float newSize);
  void set_mode(billboard_type newMode);
  gl::texture* albedo() const;
  void build();
  void sync_to_pool();

  mCLONEABLE(::scene::visual::billboard);

private:
  void ensure_pool_slot();
  math::vec2 effective_half_sizes() const;
  math::vec3 world_pos() const;

  gl::texture* m_albedo;
  int m_pool_slot;
};

} // namespace visual
} // namespace scene
#endif
