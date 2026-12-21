#include <engine/rend/rend_api.h>

#include <platforms/gles/common/gl_context.h>
#include <platforms/gles/common/shaders/shadercode.h>

#ifdef REND_HAS_DILIGENT
#include <platforms/diligent/diligent_device.h>
#endif

namespace rend {

static rend_backend_kind s_backend = REND_BACKEND_OPENGL;

rend_backend_kind
backend_kind()
{
  return s_backend;
}

void
set_backend(rend_backend_kind backend)
{
  s_backend = backend;
}

const char*
rend_backend_kind_name(rend_backend_kind backend)
{
  switch (backend) {
    case REND_BACKEND_DILIGENT:
      return "diligent";
    case REND_BACKEND_OPENGL:
    default:
      return "opengl";
  }
}

bool
rend_backend_available(rend_backend_kind backend)
{
  switch (backend) {
    case REND_BACKEND_DILIGENT:
#ifdef REND_HAS_DILIGENT
      return true;
#else
      return false;
#endif
    case REND_BACKEND_OPENGL:
    default:
      return true;
  }
}

void
init_backend()
{
  rend_backend_kind backend = backend_kind();
  if (!rend_backend_available(backend)) {
    backend = REND_BACKEND_OPENGL;
    s_backend = backend;
  }

  gl_backend::init_device();
}

void
set_editor_shader_defines(bool enabled)
{
  gl::set_editor_shader_defines(enabled);
}

}
