#ifndef ENGINE_GL_TEXTUREARRAY_H_
#define ENGINE_GL_TEXTUREARRAY_H_

#include "./texture.h"

namespace gl {

class texture_array : public gl::texture
{
public:
  texture_array(const char* name,
               platf::file_ifc* file,
               const uint32 nmaps,
               const uint32 ncols = 0,
               tex_params tparams = tex_params());

  texture_array(const char* tname,
               const uint32 twidth,
               const uint32 theight,
               const GLint tformat,
               const GLint tinternalformat,
               const GLenum ttype,
               const uint32 nmaps,
               const uint32 ncols = 0,
               tex_params tparams = tex_params());

protected:
  virtual void init();
  uint32 m_nmaps;
  uint32 m_ncols;
};

}

#endif