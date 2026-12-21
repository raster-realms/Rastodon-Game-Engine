#ifndef ENGINE_SCENE_CAMTURNTABLECTL_H_
#define ENGINE_SCENE_CAMTURNTABLECTL_H_

#include "../../math.h"
#include "../scenenode.h"
#include "./cameractl.h"

namespace scene {

  class cam_turntable_ctl:
    public ::scene::camera_ctl
  {
  public:
    cam_turntable_ctl(const structs::string& ctlname, ::scene::camera* targetCamera= NULL);
    cam_turntable_ctl(const cam_turntable_ctl& orig);
    virtual ~cam_turntable_ctl();

    math::vec3 dir;
    math::vec3 offset;
    float theta;

    virtual void update(const float dt);
    virtual void paused_update();

    mCLONEABLE(::scene::cam_turntable_ctl);

  protected:
    bool updated_static;
    void recompute_camera_props();
  };
}

#endif