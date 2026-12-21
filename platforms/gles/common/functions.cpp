#include "./functions.h"
#include "./texture.h"

namespace gl {

  void init_gl_params()
  {
    gl::texture::init_texture_params();
  }
}