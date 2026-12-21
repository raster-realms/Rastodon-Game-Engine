#include "./particle_emitter_instance.h"

#include "../../../gl.h"
#include "../../scene.h"
#include "./particle_emitter_visual.h"
#include "./particle_pool.h"

namespace scene {
namespace visual {
namespace effects {

particle_emitter_instance::particle_emitter_instance()
  : drawable_instance()
{
}

particle_emitter_instance::particle_emitter_instance(::scene::visual::drawlist& drwlist)
  : drawable_instance(drwlist)
{
}

particle_emitter_instance::particle_emitter_instance(
  const particle_emitter_instance& orig)
  : drawable_instance(orig)
{
}

particle_emitter_instance::~particle_emitter_instance() {}

void
particle_emitter_instance::update(const float dt)
{
  drawable_instance::update(dt);
  (void)dt;
}

void
particle_emitter_instance::on_instance_draw(::scene::visual::material* mat)
{
  ASSERT(mat != NULL);
  gl::shader* matshad = mat->get_shader();
  if (matshad == NULL) {
    particle_emitter_visual::instance()->curr_num_part = 0;
    return;
  }
  matshad->set_active_program(gl::shader_program::PROGRAM_RENDERPASS);
  if (matshad->active_program() != NULL) {
    matshad->active_program()->use();
  }

  if (!particle_pool::get().ready()) {
    particle_emitter_visual::instance()->curr_num_part = 0;
    return;
  }

  const _size camface_loc = matshad->get_uniform_locat("camface_trans");
  math::mat4 camface_trans;
  camface_trans.identity();
  if (::scene::scene::active_scene != NULL && ::scene::scene::active_scene->active_camera != NULL) {
    ::scene::camera* cam = ::scene::scene::active_scene->active_camera;
    camface_trans.right() = math::vec4(cam->right(), 0.0f);
    camface_trans.up() = math::vec4(cam->up(), 0.0f);
    camface_trans.dir() = math::vec4(cam->dir(), 0.0f);
  }
  gl::shader::uniform16f(camface_loc, camface_trans, false);

  particle_pool::get().bind_draw(matshad);
  particle_emitter_visual::instance()->curr_num_part = MAX_PARTICLE_POOL;
  drawable_instance::on_instance_draw(mat);
}

} // namespace effects
} // namespace visual
} // namespace scene
