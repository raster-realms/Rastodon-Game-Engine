#include "./billboard_draw_instance.h"

#include "../../lights/light_culling.h"
#include "../../scene.h"
#include "./billboard_pool.h"
#include "./billboard_visual.h"

namespace scene {
namespace visual {
namespace effects {

billboard_draw_instance::billboard_draw_instance()
  : drawable_instance()
{
}

billboard_draw_instance::billboard_draw_instance(::scene::visual::drawlist& drwlist)
  : drawable_instance(drwlist)
{
}

billboard_draw_instance::billboard_draw_instance(
  const billboard_draw_instance& orig)
  : drawable_instance(orig)
{
}

billboard_draw_instance::~billboard_draw_instance() {}

void
billboard_draw_instance::update(const float dt)
{
  drawable_instance::update(dt);
  (void)dt;
}

void
billboard_draw_instance::on_instance_draw(::scene::visual::material* mat)
{
  ASSERT(mat != NULL);
  // in shadow maps only for the sun's world bake, turned to face the sun and
  // cut out by their alpha; the live cascades leave them out
  math::vec3 sunDir;
  const bool sunBake = ::scene::sun_billboard_bake(sunDir);
  if (::scene::shadow_draw_filter_active() && !sunBake) {
    billboard_visual::instance()->curr_num_billboards = 0;
    return;
  }
  gl::shader* matshad = mat->get_shader();
  if (matshad == NULL) {
    billboard_visual::instance()->curr_num_billboards = 0;
    return;
  }
  matshad->set_active_program(gl::shader_program::PROGRAM_RENDERPASS);
  if (matshad->active_program() != NULL) {
    matshad->active_program()->use();
  }

  billboard_pool& pool = billboard_pool::get();
  if (!pool.ready()) {
    billboard_visual::instance()->curr_num_billboards = 0;
    return;
  }

  const _size camface_loc = matshad->get_uniform_locat("camface_trans");
  math::mat4 camface_trans;
  camface_trans.identity();
  math::vec3 camPos = cVEC_ZERO;
  if (::scene::scene::active_scene != NULL && ::scene::scene::active_scene->active_camera != NULL) {
    ::scene::camera* cam = ::scene::scene::active_scene->active_camera;
    cam->recompute_basis_vectors();
    camface_trans.right() = math::vec4(cam->right(), 0.0f);
    camface_trans.up() = math::vec4(cam->up(), 0.0f);
    camface_trans.dir() = math::vec4(cam->dir(), 0.0f);
    camPos = cam->pos();
  }
  if (sunBake) {
    // the "camera" far off towards the sun, so the upright billboards turn to
    // it; the light's own view and projection
    camPos = sunDir.normal() * -100000.0f;
    ::scene::camera* cam = ::scene::scene::active_scene != NULL ? ::scene::scene::active_scene->active_camera : NULL;
    if (cam != NULL) {
      gl::shader::uniform16f(matshad->get_uniform_locat("projectionMatrix"), cam->get_projection_mat4(), false);
      gl::shader::uniform16f(matshad->get_uniform_locat("viewMatrix"), cam->get_view_mat4(), false);
    }
  }
  gl::shader::uniform16f(camface_loc, camface_trans, false);
  gl::shader::uniform3f(matshad->get_uniform_locat("camPos"), camPos);
  // binary alpha in the shadow map, the usual cut-off on screen
  gl::shader::uniform1f(matshad->get_uniform_locat("uAlphaCut"), sunBake ? 0.5f : 0.01f);

  // only the billboards in view, each texture's drawn as its own run (a
  // perspective camera; anything else gets them all). The margin keeps
  // shadows from just off screen.
  {
    ::scene::camera* cam = ::scene::scene::active_scene != NULL ? ::scene::scene::active_scene->active_camera : NULL;
    const bool cull = cam != NULL && cam->projection_type == ::scene::camera::CAM_PROJ_PERSP && cam->fov > 0.0f;
    float tanX = 1.0f, tanY = 1.0f;
    if (cull) {
      const float t = tanf(cam->fov * 0.5f * cDEG2RAD);
      const float aspect = cam->aspect > 0.0f ? cam->aspect : 1.0f;
      tanX = t * (aspect >= 1.0f ? aspect : 1.0f);
      tanY = t * (aspect >= 1.0f ? 1.0f : 1.0f / aspect);
    }
    pool.build_draw_list(camPos,
                         cam != NULL ? cam->dir() : cVEC_ZERO,
                         cam != NULL ? cam->right() : cVEC_ZERO,
                         cam != NULL ? cam->up() : cVEC_ZERO,
                         tanX,
                         tanY,
                         10.0f,
                         cull);
  }

  billboard_visual* visual = billboard_visual::instance();
  visual->curr_num_billboards = 0;
  for (int ti = 0; ti < MAX_BILLBOARD_TEXTURES; ++ti) {
    if (!pool.texture_batch_active(ti) || pool.batch_count(ti) <= 0) {
      continue;
    }
    pool.bind_draw(matshad, ti);
    visual->curr_num_billboards = (_size)pool.batch_count(ti);
    visual->render(0);
    visual->curr_num_billboards = 0;
  }
}

} // namespace effects
} // namespace visual
} // namespace scene
