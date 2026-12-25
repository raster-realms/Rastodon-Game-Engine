#include <platforms/gles/common/functions.h>
#include <platforms/gles/common/texture.h>

namespace gl {

  void init_gl_params()
  {
    gl::texture::init_texture_params();
  }
}