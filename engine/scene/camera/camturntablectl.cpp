#include "./camturntablectl.h"

#include "../../geom/transform.h"
#include "../../math.h"
#include "../scene.h"

namespace scene {

cam_turntable_ctl::cam_turntable_ctl(const structs::string& ctlname,
                                     ::scene::camera* targetCamera)
  : ::scene::camera_ctl(ctlname, targetCamera)
  , updated_static(false)
  , theta(0.0f)
{
}

cam_turntable_ctl::cam_turntable_ctl(const ::scene::cam_turntable_ctl& orig)
  : ::scene::camera_ctl(orig)
  , updated_static(false)
  , theta(0.0f)
{
}

cam_turntable_ctl::~cam_turntable_ctl() {}

void
cam_turntable_ctl::recompute_camera_props()
{
  // simple game camera setup
  const float offmag = 6.0f;
  float cos_ = 0.0f, sin_ = 0.0f;
  math::fast_sincos(theta, &sin_, &cos_);
  offset = math::vec3(offmag * cos_, offmag * sin_, offmag);
  dir = offset.normal();
  offset = dir * offmag;

  ASSERT(ctx != NULL);
  geom::transform* trans_ = ctx->transform().ref();
  math::vec3 center_ = (trans_ != NULL) ? *trans_->pos : cVEC_ZERO;
  m_camera->set_pos(center_ + offset);
  m_camera->set_look_at(center_);
  m_camera->recompute_basis_vectors();
}

void
cam_turntable_ctl::paused_update()
{
  if (is_active == false || updated_static) {
    data::component::paused_update();
    return;
  }
  updated_static = true;

  recompute_camera_props();
  data::component::paused_update();
}

void
cam_turntable_ctl::update(const float dt)
{
  if (is_active == false) {
    data::component::update(dt);
    return;
  }
  updated_static = false;

  theta += dt * 1.0f;
  float pi__ = 2 * cPI;
  if (theta > pi__)
    theta = theta - pi__;

  recompute_camera_props();
  data::component::update(dt);
}

} // namespace scene