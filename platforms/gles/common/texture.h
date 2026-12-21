#ifndef ENGINE_GL_TEXTURE_H_
#define ENGINE_GL_TEXTURE_H_

#include "engine/dll.h"
#include <GL/glew.h>
#include <engine/rend/texture.h>

#include "engine/macros.h"
#include "engine/platf.h"
#include "engine/res.h"

namespace data {
class memstore_resource;
}

namespace gl {

#define MAX_LIMIT_TEX_UNITS 32

class texture : public rend::texture_ifc
{
private:
  static uint8 size_from_type(const GLenum gltype);

public:
  static ENGINE_DATA _size last_bound_tex;

  static int32 MAX_TEXTURE_UNITS;
  static ENGINE_DATA GLenum TYPE_PER_UNIT[MAX_LIMIT_TEX_UNITS];

  static void init_texture_params();

  class tex_params
  {
  public:
    tex_params(const GLint pwraps = GL_REPEAT,
              const GLint pwrapt = GL_REPEAT,
              const GLfloat pminfilt = GL_LINEAR,
              const GLfloat pmagfilt = GL_LINEAR)
      : wraps(pwraps)
      , wrapt(pwrapt)
      , minfilter(pminfilt)
      , magfilter(pmagfilt)
    {
    }
    GLint wraps, wrapt;
    GLfloat minfilter, magfilter;
  };

  texture(const char* name, tex_params tparams = tex_params());
  texture(const char* name,
          platf::file_ifc* file,
          tex_params tparams = tex_params());
  texture(const char* tname,
          const uint32 twidth,
          const uint32 theight,
          const GLint tformat = GL_RGBA,
          const GLint tinternalformat = GL_RGBA,
          const GLenum ttype = GL_UNSIGNED_BYTE,
          tex_params tparams = tex_params(),
          uint8* texdata = NULL,
          _size texlen = 0);

  virtual ~texture();
  void bind(unsigned int unit) override;
  static void unbind(const unsigned int unit);

  rend::TextureHandle handle() const override { return m_texture; }
  uint32 width() const override { return m_width; }
  uint32 height() const override { return m_height; }
  rend::texture_format format() const override;
  void read_pixels_rgba_float(float* data, _size floatCount) override;
  // a depth texture's values, one float per texel
  void read_depth_float(float* data, _size floatCount);
  void upload_sub_image(uint32 x,
                        uint32 y,
                        uint32 width,
                        uint32 height,
                        const void* pixels) override;

  void set_usage_memstore_asset(data::memstore_resource* asset);

  bool reload_from_file(platf::file_ifc* file);
  void apply_params(const tex_params& tparams);
  void configure_shadow_depth_sampler();
  inline const int getWidth() const { return m_width; }
  inline const int getHeight() const { return m_height; }
  inline const GLuint id() const { return m_texture; }
  inline void getFormatInfo(GLint& iformat, GLenum& typ) const
  {
    iformat = m_internalformat;
    typ = m_type;
  }

  inline uint32 numComponents()
  {
    switch (m_internalformat) {
      case GL_RGB:
      case GL_RGB8:
      case GL_RGB16F:
      case GL_RGB32F:
        return 3;
      case GL_RGBA:
      case GL_RGBA8:
      case GL_RGBA16F:
      case GL_RGBA32F:
        return 4;
      case GL_RG:
      case GL_RG8:
        return 2;
      default:
        return 1;
    }
  }

  inline GLenum texture_type() { return m_texturetype; }

  inline uint32 typeSizeMult() { return texture::size_from_type(m_type); }
  inline uint32 size() { return m_width * m_height * numComponents(); }

  structs::string name;

protected:
  // texture(){}
  virtual void init();

  void imagedata_reset();
  void imagedata_init_empty();
  void imagedata_init_file(platf::file_ifc* file);
  void imagedata_init_str(uint8* str, _size strsiz);

  void create_texture();
  void post_create_texture();

  void flip_tex_y();

  GLuint m_texture;
  uint8* m_imageData;
  uint32 m_width, m_height;

  GLint m_format;
  GLint m_internalformat;
  GLenum m_type;

  tex_params m_params;

  GLenum m_texturetype;

  data::memstore_resource* m_usageMemstoreAsset = NULL;
};

gl::texture*
create_depthmap(const structs::string& name,
                const uint32 twidth,
                const uint32 theight);

}

#endif