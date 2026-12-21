#ifndef ENGINE_SCENE_FIXEDVIEWCTL_H_
#define ENGINE_SCENE_FIXEDVIEWCTL_H_

#include "../../geom.h"
#include "../../math.h"
#include "../scenenode.h"
#include "./cameractl.h"


namespace scene {

class fixed_view_ctl : public ::scene::camera_ctl
//, public input::input_hndl
{
 public:
  fixed_view_ctl(const structs::string& ctlname,
                 ::scene::camera* targetCamera = NULL);
  fixed_view_ctl(const fixed_view_ctl& orig);
  virtual ~fixed_view_ctl();

  float distance;
  math::vec3 dir;
  geom::frustrum cull_frustrum;

  // virtual void handle_keyevent(int keycode, int keystate);
  virtual void paused_update();
  virtual void update(const float dt);

  mCLONEABLE(::scene::fixed_view_ctl);

 protected:
  void recompute_camera_basis();
  math::vec3 last_cam[2];
};
}  // namespace scene

#endif