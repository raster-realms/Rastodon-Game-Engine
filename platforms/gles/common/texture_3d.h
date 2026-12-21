#ifndef REND_BACKENDS_GL_TEXTURE_3D_H_
#define REND_BACKENDS_GL_TEXTURE_3D_H_

#include <GL/glew.h>
#include <engine/rend/texture_3d.h>

namespace gl {

class texture_3d : public rend::texture_3d_ifc
{
public:
  texture_3d();
  ~texture_3d() override;

  rend::TextureHandle handle() const override { return m_texture; }
  uint32 width() const override { return m_width; }
  uint32 height() const override { return m_height; }
  uint32 depth() const override { return m_depth; }

  void set_image(uint32 width,
                 uint32 height,
                 uint32 depth,
                 const float* rgba) override;
  void set_repeating_cube(uint32 size) override;
  void read_rgba_float(float* data, _size floatCount) override;
  void bind(uint32 unit) override;
  bool bind_layer_target(uint32 layer) override;

private:
  texture_3d(const texture_3d&);
  texture_3d& operator=(const texture_3d&);

  GLuint m_texture;
  GLuint m_layer_fbo; // made on the first bind_layer_target
  uint32 m_width, m_height, m_depth;
};

}

#endif
