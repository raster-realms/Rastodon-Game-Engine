#ifndef ENGINE_GL_FRAMEBUFFER_H_
#define ENGINE_GL_FRAMEBUFFER_H_

#include <GL/glew.h>
#include <engine/rend/rendertarget.h>

#include "engine/macros.h"
#include "engine/platf.h"
#include "engine/res.h"

#include "./shaders/shader.h"
#include "./texture.h"

namespace gl {

class framebuffer : public rend::render_target_ifc
{
public:
  static void create_render_quad();
  static void draw_screen_quad();
  typedef void (*RENDER_QUAD_BIND_FN)(gl::shader* shader, void* userdata);

  static void render_quad(
    gl::shader* screenshader,
    const structs::hashmap<structs::string, gl::texture*>& textures,
    const math::vec4& screenbounds,
    structs::hashmap<structs::string, structs::triple<float*, int, int>>*
      screen_space_uniforms = NULL,
    RENDER_QUAD_BIND_FN afterUseBind = NULL,
    void* afterUseUserdata = NULL);

  static void render_quad_multi(
    gl::shader* screenshader,
    const structs::hashmap<structs::string, gl::texture*>& textures,
    const math::vec4& screenbounds,
    structs::hashmap<structs::string, structs::triple<float*, int, int>>*
      screen_space_uniforms = NULL,
    int numberOfInstances = 1);

  static void delete_screen_quad();

  enum tex_buffer_type
  {
    FB_TEX_COLOR = 0,
    FB_TEX_DEPTH = 1,
    FB_TEX_SIZE = 2
  };

  framebuffer(const uint32 framewidth,
              const uint32 frameheight,
              const structs::list<gl::texture*>& colormaps,
              gl::texture* depthmap = NULL);
  framebuffer(platf::display* display,
              const structs::list<gl::texture*>& colormaps,
              gl::texture* depthmap = NULL);
  virtual ~framebuffer();

  virtual void bind();
  void bind_preserve();

  void bind_id_pass();

  rend::RenderTargetHandle handle() const override { return m_frameBufferObject; }
  rend::texture_ifc* color_attachment(uint32 index) override;
  rend::texture_ifc* depth_attachment() override;

  void read_region_rgba(const int x,
                        const int y,
                        const int w,
                        const int h,
                        GLubyte* colorOut) const;

  void read_region_rgba_depth(const int x,
                              const int y,
                              const int w,
                              const int h,
                              GLubyte* colorOut,
                              GLuint* depthOut) const;

  void read_region_attachment_rgba_float(const int attachmentIndex,
                                         const int x,
                                         const int y,
                                         const int w,
                                         const int h,
                                         float* rgbaOut) const;

  void set_colormap_texture(gl::texture* newColorMapTex,
                            _size colorMapIndex,
                            bool clear = true);
  void set_depthmap_texture(gl::texture* newDepthMapTex, bool clear = true);

  virtual void rebind();
  virtual void unbind();

  // the framebuffer bound now, and binding one back by that id: for passes
  // that must leave the binding as they found it
  static int32 current_binding();
  static void bind_binding(int32 fbo);

  inline const int getWidth() const { return m_width; }
  inline const int getHeight() const { return m_height; }

  inline void set_display(platf::display* displ) { m_display = displ; }

  // protected:
  virtual void init(const structs::list<gl::texture*>& colormaps,
                    gl::texture* depthmap = NULL);
  GLuint m_frameBufferObject;

  // framebuffer texture units
  GLuint* m_texturepnts;
  GLuint* m_colorbuffs;

  uint32 m_width, m_height, m_texnum, m_colorbuffnum;
  platf::display* m_display;
  structs::list<gl::texture*> m_colormap_textures;
  gl::texture* m_depth_texture;
};

}

#endif