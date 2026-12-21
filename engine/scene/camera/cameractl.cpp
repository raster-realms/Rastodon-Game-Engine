#include "./cameractl.h"

#include "../../input.h"
#include "../../math.h"
#include "../../platf.h"

namespace scene {

camera_ctl::camera_ctl(const structs::string& ctlname,
                       ::scene::camera* targetCamera)
  : data::component((uint32)data::component_type::COMP_CAMERACTL)
  , m_camera(targetCamera)
  , is_active(false)
{
}

camera_ctl::camera_ctl(const camera_ctl& orig)
  : data::component(orig)
  , is_active(false)
  , m_camera(NULL)
{
}

camera_ctl::~camera_ctl()
{
  is_active = false;
  /*if (m_camera != NULL) {
    m_camera->set_camctl(NULL);
  }*/
  m_camera = NULL;
}

void
camera_ctl::update(const float dt)
{
  m_camera->recompute_basis_vectors();
  data::component::update(dt);
}
void
camera_ctl::paused_update()
{
  m_camera->recompute_basis_vectors();
  data::component::paused_update();
}

void
camera_ctl::reset()
{
  m_camera = NULL;
  is_active = false;
}
} // namespace scene