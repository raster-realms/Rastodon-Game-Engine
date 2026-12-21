#ifndef REND_REND_API_H_
#define REND_REND_API_H_

#include "engine/ext.h"

namespace rend {

enum rend_backend_kind : uint8
{
  REND_BACKEND_OPENGL = 0,
  REND_BACKEND_DILIGENT = 1,
};

rend_backend_kind
backend_kind();
void
set_backend(rend_backend_kind backend);

const char*
rend_backend_kind_name(rend_backend_kind backend);
bool
rend_backend_available(rend_backend_kind backend);
void
init_backend();

void
set_editor_shader_defines(bool enabled);

}

#endif