#include "./trail_instance.h"

namespace scene {
namespace visual {
namespace effects {

trail_instance::trail_instance()
  : drawable_instance()
  , n_points(trail_visual::npnts)
  , alpha(0.0f)
  , width(7.0f)
{
  for (int i = 0; i < TRAIL_NPNTS; i++) {
    transf[i].identity();
  }
  hide();
}

trail_instance::trail_instance(::scene::visual::drawlist& drwlist)
  : drawable_instance(drwlist)
  , n_points(trail_visual::npnts)
  , alpha(0.0f)
  , width(7.0f)
{
  for (int i = 0; i < TRAIL_NPNTS; i++) {
    transf[i].identity();
  }
  hide();
}

trail_instance::trail_instance(const trail_instance& orig)
  : drawable_instance(orig)
  , n_points(orig.n_points)
  , alpha(orig.alpha)
  , width(orig.width)
{
  for (int i = 0; i < TRAIL_NPNTS; i++) {
    transf[i] = orig.transf[i];
  }
}

trail_instance::~trail_instance() {}

void
trail_instance::update(const float dt)
{
  alpha -= 1.2f * dt;
  if (alpha < 0.0f) {
    hide();
    alpha = 0.0f;
  }
  drawable_instance::update(dt);
}

void
trail_instance::on_instance_draw(::scene::visual::material* mat)
{
  ASSERT(mat != NULL);
  gl::shader* matshad = mat->get_shader();

  static _size transforms_loc = cNPOS;
  static _size width_loc = cNPOS;
  static _size total_p_loc = cNPOS;
  static _size t_end_loc = cNPOS;
  static _size t_alpha_loc = cNPOS;
  static _size line_color_loc = cNPOS;

  if (transforms_loc == cNPOS) {
    transforms_loc = matshad->get_uniform_locat("transforms");
    width_loc = matshad->get_uniform_locat("width");
    total_p_loc = matshad->get_uniform_locat("total_p");
    t_end_loc = matshad->get_uniform_locat("t_end");
    t_alpha_loc = matshad->get_uniform_locat("t_alpha");
    line_color_loc = matshad->get_uniform_locat("line_color");
  }

  gl::shader::uniform16fxN(
    transforms_loc, &transf[0], trail_visual::npnts, false);
  gl::shader::uniform1f(width_loc, width);
  gl::shader::uniform1f(total_p_loc, (float)n_points);
  gl::shader::uniform1f(t_end_loc, 0.90f);
  gl::shader::uniform1f(t_alpha_loc, alpha);
  gl::shader::uniform3f(
    line_color_loc, math::vec3(250.0f / 255.0f, 232.0f / 255.0f, 160.0f / 255.0f));

  drawable_instance::on_instance_draw(mat);
}

} // namespace effects
} // namespace visual
} // namespace scene
