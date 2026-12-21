#ifndef ENGINE_SCENE_CAMFPSCTL_H_
#define ENGINE_SCENE_CAMFPSCTL_H_

#include "../../dll.h"
#include "../../math.h"
#include "./cameractl.h"

namespace scene {

class cam_fps_ctl : public ::scene::camera_ctl
{
public:
  static ENGINE_DATA float CAMERA_ACC;
  static ENGINE_DATA float CAMERA_ROTATION_SPEED;

  cam_fps_ctl(const structs::string& ctlname,
              ::scene::camera* targetCamera = NULL);
  virtual ~cam_fps_ctl();

  float distance;
  math::vec3 dir;
  math::vec3 vel;

  bool freemouse;

  // virtual void handle_keyevent(const input::key_event_args& args);
  // virtual void handle_mouseButtonEvent(const int code, const int
  // buttonstate);

  void handle_mouseMoveEvent(const float dt);
  void handle_keyboardEvent(const float dt);

  virtual void update(const float dt);
  virtual void paused_update();

  mCLONEABLE(::scene::cam_fps_ctl);

  virtual void reset();

protected:
  bool updated_static;
};
} // namespace scene

#endif