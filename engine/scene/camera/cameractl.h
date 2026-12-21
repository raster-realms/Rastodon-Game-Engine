#ifndef ENGINE_SCENE_CAMERACTL_H_
#define ENGINE_SCENE_CAMERACTL_H_

#include "../../input.h"
#include "../../math.h"

#include "../../data/objects.h"
#include "./camera.h"

namespace scene {

class camera_ctl : public data::component
{
  friend class camera;

public:
  camera_ctl(const structs::string& ctlname,
             ::scene::camera* targetCamera = NULL);
  camera_ctl(const camera_ctl& orig);
  virtual ~camera_ctl();

  mCLONEABLE(::scene::camera_ctl);

  virtual void update(const float dt);
  virtual void paused_update();

  virtual void reset();
  inline ::scene::camera* camera() const { return m_camera; }
  inline void set_camera(::scene::camera* cam) { m_camera = cam; }
  bool is_active;

protected:
  ::scene::camera* m_camera;
};
}

#endif