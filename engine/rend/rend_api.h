#ifndef REND_REND_API_H_
#define REND_REND_API_H_

#include "engine/ext.h"

namespace rend {

// What a renderer from outside the engine asks of the passes. Set it before
// init_backend; left alone, the passes draw with plain GL.
struct backend_hooks
{
  // binds the window's target before the last pass draws to it
  void (*bind_window_target)();
  // uniforms are set on the program they belong to, not the one in use
  bool program_uniforms;
};

void
set_backend_hooks(const backend_hooks& hooks);
const backend_hooks&
get_backend_hooks();

void
init_backend();

void
set_editor_shader_defines(bool enabled);

}

#endif