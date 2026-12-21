#ifndef ENGINE_SCENE_VISUAL_TEXT_LABEL_H_
#define ENGINE_SCENE_VISUAL_TEXT_LABEL_H_

#include "../../../structs/string.h"
#include "./billboard.h"
#include "./meshinstance.h"

namespace gl {
class texture;
}

namespace scene {
namespace visual {

class text_label : public ::scene::visual::mesh_instance
{
public:
  static const int MAX_GLYPHS = 128;

  text_label();
  text_label(const text_label& orig);
  virtual ~text_label();

  virtual void init();
  virtual void uninit();
  virtual void update(const float dt);
  virtual void paused_update();
  virtual void update_basis();
  void on_property_changed(bool silent) override;

  bool enabled;
  bool fixed_screen_size;
  billboard::billboard_type type;
  float size;
  math::vec4 color;
  structs::string text;

  void set_text(const char* value);
  void set_size(float newSize);
  void set_color(const math::vec4& newColor);
  void set_mode(billboard::billboard_type newMode);
  gl::texture* albedo() const;
  void build();
  void sync_to_pool();

  mCLONEABLE(::scene::visual::text_label);

private:
  struct glyph_info
  {
    int pool_slot;
    float local_x;
    float local_y;
    float width;
    float height;
    math::vec4 uv;
  };

  void release_glyphs();
  void rebuild_layout();
  float layout_scale() const;
  math::vec3 world_pos() const;
  int font_shader_mode() const;

  gl::texture* m_font_tex;
  glyph_info m_glyphs[MAX_GLYPHS];
  int m_glyph_count;
};

} // namespace visual
} // namespace scene
#endif
