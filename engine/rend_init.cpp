#include "./rend_init.h"

#include <engine/rend/rend_api.h>
#include <platforms/gles/common/functions.h>
#include <platforms/gles/common/glstate.h>

#include "./scene/visual/core/drawlist.h"

static void
reset_drawing_callback()
{
  ::scene::visual::drawlist::reset_drawing();
}

void
engine_rend_init()
{
  rend::init_backend();
  gl::init_gl_params();
  gl::set_reset_drawing_callback(reset_drawing_callback);
}
