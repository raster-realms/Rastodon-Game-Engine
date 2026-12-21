#include "./fixedviewctl.h"

#include "../../geom/transform.h"

namespace scene {

fixed_view_ctl::fixed_view_ctl(const structs::string& ctlname,
                               ::scene::camera* targetCamera)
  : ::scene::camera_ctl(ctlname, targetCamera)
  , distance(15.0f)
  , dir(math::vec3(0.0f, -0.25f, 0.5).normal())
{
}

fixed_view_ctl::fixed_view_ctl(const fixed_view_ctl& orig)
  : ::scene::camera_ctl(orig)
{
}

fixed_view_ctl::~fixed_view_ctl() {}

void
fixed_view_ctl::recompute_camera_basis()
{
  if ((ctx != NULL && !ctx->transform()->is_changed()) &&
      (m_camera->pos() == last_cam[0] || m_camera->dir() == last_cam[1])) {
    return;
  }
  // could potentially cause issues, if transform gets newly created at the next
  // line... if(ctx == NULL || !ctx->transform()->is_changed()) { return; }

  ASSERT(ctx != NULL);
  geom::transform* trans_ = ctx->transform().ref();
  math::vec3 pos__ = (trans_ != NULL) ? *trans_->pos : cVEC_ZERO;

  math::vec3 ress_ = pos__ + (dir * distance);

  m_camera->set_pos(ress_);
  m_camera->set_look_at(pos__);

  cull_frustrum.recomputePlanes(m_camera->get_projection_view_mat4());
  m_camera->recompute_basis_vectors();

  last_cam[0] = m_camera->pos();
  last_cam[1] = m_camera->dir();
}

void
fixed_view_ctl::paused_update()
{
  if (is_active == false) {
    data::component::paused_update();
    return;
  }

  recompute_camera_basis();
  data::component::paused_update();
}

void
fixed_view_ctl::update(const float dt)
{
  if (is_active == false) {
    data::component::update(dt);
    return;
  }

  recompute_camera_basis();
  data::component::update(dt);
}
} // namespace scene