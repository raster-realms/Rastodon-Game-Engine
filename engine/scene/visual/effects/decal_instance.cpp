#include "./decal_instance.h"

#include "../core/drawlist.h"
#include "./effects.h"

#include <platforms/gles/common/shaders/shader.h>
#include <platforms/gles/common/texture.h>

namespace scene {
namespace visual {
namespace effects {

decal_instance::decal_instance()
  : drawable_instance()
  , alpha(0.0f)
  , lifetime(1.0f)
  , albedo(NULL)
  , strength(1.0f)
  , fade_time(0.0f)
  , uv(1.0f, 1.0f, 0.0f, 0.0f)
{
  hide();
}

decal_instance::decal_instance(::scene::visual::drawlist& drwlist)
  : drawable_instance(drwlist)
  , alpha(0.0f)
  , lifetime(1.0f)
  , albedo(NULL)
  , strength(1.0f)
  , fade_time(0.0f)
  , uv(1.0f, 1.0f, 0.0f, 0.0f)
{
  hide();
}

decal_instance::decal_instance(const decal_instance& orig)
  : drawable_instance(orig)
  , alpha(orig.alpha)
  , lifetime(orig.lifetime)
  , albedo(orig.albedo)
  , strength(orig.strength)
  , fade_time(orig.fade_time)
  , uv(orig.uv)
{
}

decal_instance::~decal_instance() {}

void
decal_instance::set_world_basis(const math::basis& basis)
{
  drawable_instance::datactx* visData = dataobj();
  if (visData == NULL) {
    return;
  }
  visData->set_from_basis(basis);
  ::scene::visual::drawlist* drawList = drawlist()->ref;
  if (drawList != NULL) {
    drawList->update_instances_data(this);
  }
}

void
decal_instance::update(const float dt)
{
  if (alpha > 0.0f && !pinned) {
    alpha -= dt / math::fmax(lifetime, 1e-4f);
    if (alpha <= 0.0f) {
      alpha = 0.0f;
      hide();
    }
  }
  drawable_instance::update(dt);
}

void
decal_instance::on_instance_draw(::scene::visual::material* mat)
{
  ASSERT(mat != NULL);
  gl::shader* matshad = mat->get_shader();

  const _size alpha_loc = matshad->get_uniform_locat("decal_alpha");
  if (alpha_loc != cNPOS) {
    const float left = alpha * lifetime; // seconds
    const float fade = fade_time > 0.0f ? math::fmin(left / fade_time, 1.0f) : alpha;
    gl::shader::uniform1f(alpha_loc, strength * fade);
  }
  const _size uv_loc = matshad->get_uniform_locat("decal_uv");
  if (uv_loc != cNPOS) {
    gl::shader::uniform4f(uv_loc, uv.x, uv.y, uv.z, uv.w);
  }

  const _size has_albedo_loc = matshad->get_uniform_locat("hasAlbedo");
  const _size albedo_loc = matshad->get_uniform_locat("uAlbedo");
  const int hasAlbedo = albedo != NULL ? 1 : 0;
  if (has_albedo_loc != cNPOS) {
    gl::shader::uniform1i(has_albedo_loc, hasAlbedo);
  }
  if (hasAlbedo != 0 && albedo_loc != cNPOS) {
    albedo->bind(0);
    gl::shader::texsampler(albedo_loc, 0);
  }

  gl::texture* gpos = deferred_decal_gbuffer_pos();
  gl::texture* gnrm = deferred_decal_gbuffer_normal();
  const _size pos_loc = matshad->get_uniform_locat("screen_position");
  const _size nrm_loc = matshad->get_uniform_locat("screen_normal");
  if (gpos != NULL && pos_loc != cNPOS) {
    gpos->bind(1);
    gl::shader::texsampler(pos_loc, 1);
  }
  if (gnrm != NULL && nrm_loc != cNPOS) {
    gnrm->bind(2);
    gl::shader::texsampler(nrm_loc, 2);
  }

  drawable_instance::on_instance_draw(mat);
}

} // namespace effects
} // namespace visual
} // namespace scene
