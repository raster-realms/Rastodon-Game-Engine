#ifndef ENGINE_SCENE_VISUAL_EFFECTS_BILLBOARD_POOL_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_BILLBOARD_POOL_H_

#include "../../../math.h"

namespace gl {
class shader;
class texture;
}

namespace scene {
namespace visual {

class billboard;

namespace effects {

#define BILLBOARD_TEX_W 64
#define BILLBOARD_TEX_H 64
#define MAX_BILLBOARD_POOL (BILLBOARD_TEX_W * BILLBOARD_TEX_H)
#define MAX_BILLBOARD_TEXTURES 32

class billboard_pool
{
public:
  static billboard_pool& get();

  void init();
  void uninit();
  bool ready() const;

  void begin_frame();
  void end_frame();

  int acquire(void* owner);
  int spawn(const math::vec3& pos,
            float halfSizeX,
            float halfSizeY,
            int mode,
            gl::texture* albedo);
  void release(int slot);
  // an upright one lit as a tree's crown (billboard.frag): 1 an egg round its
  // middle (-1 the picture's bottom, 1 its top), 2 a cone; 0 flat
  void set_crown(int slot, int shape, float middle);

  void set_slot(int slot,
                const math::vec3& pos,
                float halfSizeX,
                float halfSizeY,
                int mode,
                bool active,
                gl::texture* albedo,
                const math::vec4& glyphUv = math::vec4(0.0f, 0.0f, 1.0f, 1.0f),
                const math::vec4& tint = math::vec4(1.0f, 1.0f, 1.0f, 1.0f),
                const math::vec2& planeOffset = math::vec2(0.0f, 0.0f));

  // the active slots to draw, grouped by texture into the index texture.
  // With `cull`, only those in the camera's view cone (widened by `margin`
  // metres, so shadows from just off screen still fall in) are listed.
  // Rebuilt only when a slot or the camera changed.
  void build_draw_list(const math::vec3& camPos,
                       const math::vec3& camDir,
                       const math::vec3& camRight,
                       const math::vec3& camUp,
                       float tanX,
                       float tanY,
                       float margin,
                       bool cull);
  // how many of a texture's billboards build_draw_list kept
  int batch_count(int textureIndex) const;

  void bind_draw(gl::shader* shader, int textureIndex);
  void resync_fixed_screen_labels();
  void upload_if_dirty();
  int texture_count() const;
  bool texture_batch_active(int textureIndex) const;
  gl::texture* texture_at(int textureIndex) const;

protected:
  billboard_pool();
  ~billboard_pool();

  void ensure_gpu();
  void clear_cpu();
  void upload_state();
  int register_texture(gl::texture* tex);
  void refresh_texture_active_counts();
  void count_slot(int slot, int delta);

  gl::texture* m_state;
  gl::texture* m_extra;
  gl::texture* m_glyph;
  gl::texture* m_color;
  gl::texture* m_local;
  gl::texture* m_index; // draw list: slot ids, each texture's run together
  gl::texture* m_textures[MAX_BILLBOARD_TEXTURES];
  int m_tex_active_count[MAX_BILLBOARD_TEXTURES];

  math::vec4 m_state_cpu[MAX_BILLBOARD_POOL];
  math::vec4 m_extra_cpu[MAX_BILLBOARD_POOL];
  math::vec4 m_glyph_cpu[MAX_BILLBOARD_POOL];
  math::vec4 m_color_cpu[MAX_BILLBOARD_POOL];
  math::vec4 m_local_cpu[MAX_BILLBOARD_POOL];
  math::vec4 m_index_cpu[MAX_BILLBOARD_POOL];
  int m_batch_offset[MAX_BILLBOARD_TEXTURES];
  int m_batch_count[MAX_BILLBOARD_TEXTURES];
  bool m_list_dirty;    // a slot changed since the draw list was built
  float m_list_key[14]; // the camera it was built for
  int m_high;           // slots in use are below this

  void* m_owners[MAX_BILLBOARD_POOL];
  int m_free_stack[MAX_BILLBOARD_POOL];
  int m_free_count;
  int m_tex_count;
  int m_cursor;
  bool m_inited;
  bool m_dirty;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
