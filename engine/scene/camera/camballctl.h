#ifndef ENGINE_SCENE_BALLCAMCTL_H_
#define ENGINE_SCENE_BALLCAMCTL_H_

#include "../../input.h"
#include "../../math.h"

#include "./camera.h"

#include "./cameractl.h"

namespace scene {

class cam_ball_ctl : public ::scene::camera_ctl
{
public:
  static math::vec3 orbit_rest_direction();
  static math::quat quat_from_to(const math::vec3& fromUnit,
                                 const math::vec3& toUnit);
  static math::quat orientation_for_orbit_offset(const math::vec3& offsetUnit);

public:
  cam_ball_ctl(const structs::string& ctlname, ::scene::camera* targetCamera);
  virtual ~cam_ball_ctl();

  void start_ball_camera();
  void stop_ball_camera();
  void sync_from_camera();
  void set_orbit_orientation(const math::quat& orient, const float dist);
  void set_orbit_offset_direction(const math::vec3& offsetUnit, const float dist);
  void set_orbit_distance(const float dist);
  void orbit_by_pixel_delta(const float mouseDeltaX, const float mouseDeltaY);

  void update(const float dt) override;
  void paused_update() override;

  void reset() override;

public:
  bool ball_enabled = false;
  bool orbit_skip_frame_delta = false;

  float rotation_speed = 1.0f;
  float radius = 5.0f;

  math::vec2 last_mouse_pos = math::vec2(0.0f);
  math::quat m_orbit_rot = math::quat(0.0f, 0.0f, 0.0f, 1.0f);

private:
  void apply_orbit_to_camera() const;
  void apply_vertical_orbit(const float mouseDeltaY, const float sens);
};

}
#endif
