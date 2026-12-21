#include <engine/rend/rend_api.h>

#include <platforms/gles/common/gl_context.h>
#include <platforms/gles/common/shaders/shadercode.h>

namespace rend {

static backend_hooks s_hooks = { NULL, false };

void
set_backend_hooks(const backend_hooks& hooks)
{
  s_hooks = hooks;
}

const backend_hooks&
get_backend_hooks()
{
  return s_hooks;
}

void
init_backend()
{
  gl_backend::init_device();
}

void
set_editor_shader_defines(bool enabled)
{
  gl::set_editor_shader_defines(enabled);
}

}
