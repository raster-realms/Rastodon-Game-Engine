#include "./debuginstance.h"

#include <engine/rend/rend.h>
#include "../../scene.h"

namespace scene {
namespace visual {
namespace debug {

const uint32 debug_instance::MAX_TRANSFORMS = DEBUG_INSTANCE_MAX_TRANSFORMS;

debug_instance::debug_instance()
  : ::scene::visual::drawable_instance()
  , kind(debug_type::EMPTY)
  , line_width(2)
  , line_style(0)
  , line_color(0.0f, 0.0f, 1.0f, 1.0f)
{
}

debug_instance::debug_instance(debug_type type, ::scene::visual::drawlist& drwlst)
  : ::scene::visual::drawable_instance(drwlst)
  , kind(type)
  , line_width(2)
  , line_style(0)
  , line_color(0.0f, 0.0f, 1.0f, 1.0f)
//, visible(true)
{
  set_visibility(true);
  // init the custom debug localspace transforms
  /*for (_size ti = 0; ti < debug_instance::MAX_TRANSFORMS; ti++)
    debug_transforms[ti].identity();*/
}

debug_instance::debug_instance(const debug_instance& orig)
  : ::scene::visual::drawable_instance(orig)
  , kind(orig.kind)
  , line_width(orig.line_width)
  , line_style(orig.line_style)
  , line_color(orig.line_color)
//, visible(true)
{
  set_visibility(true);
  // TODO: not sure about the visibility
}

debug_instance::~debug_instance() {}

void
debug_instance::on_instance_draw(::scene::visual::material* mat)
{
  ASSERT(mat != NULL);
  gl::shader* matshad = mat->get_shader();
  gl::shader_program* prog = matshad != NULL ? matshad->active_program() : NULL;
  const _size line_color_locat_ =
    prog != NULL ? prog->cached_uniform_loc(cNPOS, "line_color") : cNPOS;

  float drawWidth = (float)line_width;
#ifdef ENV_MODE_DEBUG
  if (::scene::g_gpu_pick_pass_active) {
    drawWidth = math::fmax(drawWidth, 3.0f) * 1.4f;
  } else {
    drawWidth = math::fmax(drawWidth, 2.0f);
  }
#endif
  rend::context()->set_line_width(drawWidth);
#if !(ENV_PLATF == cENV_WEB)
  rend::context()->set_point_size(drawWidth + 2.0f);
#endif

  if (line_color_locat_ != cNPOS) {
    gl::shader::uniform3f(line_color_locat_, line_color.xyz());
  }

  /*_size numtrans = debug_drawable::get_drawable(debug_type)->num_transforms();
  if (numtrans > 0) {
    gl::shader::uniform16fxN(matrices_locat_, &debug_transforms[0], numtrans,
                             false);
  }*/
  return drawable_instance::on_instance_draw(mat);
}

} // namespace debug
} // namespace visual
} // namespace scene