#include "./camballctl.h"

#include "../../physics.h"
#include "../scene.h"
#include "../scenenode.h"

namespace scene {

math::vec3
cam_ball_ctl::orbit_rest_direction()
{
  return -cGLOBAL_VEC_FORWARD;
}

math::quat
cam_ball_ctl::quat_from_to(const math::vec3& fromUnit, const math::vec3& toUnit)
{
  const float dot = fromUnit.dot(toUnit);
  if (dot > 0.9999f) {
    return math::quat(0.0f, 0.0f, 0.0f, 1.0f);
  }
  if (dot < -0.9999f) {
    math::vec3 axis = cGLOBAL_VEC_UP.cross(fromUnit);
    if (axis.length2() < 1e-8f) {
      axis = cGLOBAL_VEC_SIDE.cross(fromUnit);
    }
    return math::quat(axis.normal(), cPI);
  }
  const math::vec3 axis = fromUnit.cross(toUnit).normal();
  return math::quat(axis, ::acosf(math::clamp(dot, -1.0f, 1.0f)));
}

math::quat
cam_ball_ctl::orientation_for_orbit_offset(const math::vec3& offsetUnit)
{
  const math::vec3 up = cGLOBAL_VEC_UP;
  const math::vec3 rest = orbit_rest_direction();

  const math::vec3 restH = rest - up * rest.dot(up);
  const math::vec3 offH = offsetUnit - up * offsetUnit.dot(up);
  if (restH.length2() < 1e-8f || offH.length2() < 1e-8f) {
    return quat_from_to(rest, offsetUnit);
  }

  const math::vec3 restHn = restH.normal();
  const math::vec3 offHn = offH.normal();
  const float sinY = restHn.cross(offHn).dot(up);
  const float cosY = restHn.dot(offHn);
  const float yaw = math::atan2(sinY, cosY);

  const math::quat yawQ(up, yaw);
  const math::vec3 yawedRest = (yawQ * rest).normal();
  const math::quat pitchQ = quat_from_to(yawedRest, offsetUnit);
  return (pitchQ * yawQ).normal();
}

cam_ball_ctl::cam_ball_ctl(const structs::string& ctlname,
                           ::scene::camera* targetCamera)
  : camera_ctl(ctlname, targetCamera)
  , ball_enabled(false)
  , orbit_skip_frame_delta(false)
  , rotation_speed(1.0f)
  , radius(5.0f)
  , last_mouse_pos(math::vec2(0.0f))
  , m_orbit_rot(0.0f, 0.0f, 0.0f, 1.0f)
{
}

cam_ball_ctl::~cam_ball_ctl() {}

void
cam_ball_ctl::apply_orbit_to_camera() const
{
  if (m_camera == NULL) {
    return;
  }
  const math::vec3 offset =
    m_orbit_rot * (orbit_rest_direction() * radius);
  m_camera->set_pos(m_camera->look_at() + offset);
  m_camera->recompute_basis_vectors();
}

void
cam_ball_ctl::paused_update()
{
  update(physics::clock::global.dt);
}

void
cam_ball_ctl::reset()
{
  ball_enabled = false;
  orbit_skip_frame_delta = false;
  camera_ctl::reset();
  m_orbit_rot = math::quat(0.0f, 0.0f, 0.0f, 1.0f);
  radius = 5.0f;
}

void
cam_ball_ctl::sync_from_camera()
{
  if (m_camera == NULL) {
    return;
  }
  m_camera->recompute_basis_vectors();
  const math::vec3 pivot = m_camera->look_at();
  const math::vec3 offset = m_camera->pos() - pivot;
  const float dist = offset.length();
  if (dist < 1e-8f) {
    return;
  }
  radius = dist;
  math::quat newRot = orientation_for_orbit_offset(offset.normal());
  if (m_orbit_rot.dot(newRot) < 0.0f) {
    newRot = newRot * -1.0f;
  }
  m_orbit_rot = newRot.normal();
}

void
cam_ball_ctl::set_orbit_orientation(const math::quat& orient, const float dist)
{
  math::quat newRot = orient.normal();
  if (m_orbit_rot.dot(newRot) < 0.0f) {
    newRot = newRot * -1.0f;
  }
  m_orbit_rot = newRot;
  radius = math::fmax(0.15f, dist);
  apply_orbit_to_camera();
}

void
cam_ball_ctl::set_orbit_offset_direction(const math::vec3& offsetUnit,
                                         const float dist)
{
  set_orbit_orientation(orientation_for_orbit_offset(offsetUnit), dist);
}

void
cam_ball_ctl::set_orbit_distance(const float dist)
{
  radius = math::fmax(0.15f, dist);
  apply_orbit_to_camera();
}

void
cam_ball_ctl::apply_vertical_orbit(const float mouseDeltaY, const float sens)
{
  if (math::fabsf(mouseDeltaY) < 1e-8f) {
    return;
  }

  static const float maxVertical = math::fast_sin(89.0f * cDEG2RAD);
  const math::vec3 camRight = (m_orbit_rot * cGLOBAL_VEC_SIDE).normal();
  const float angle = -mouseDeltaY * sens;
  if (math::fabsf(angle) < 1e-8f) {
    return;
  }

  math::quat trial =
    (math::quat(camRight, angle) * m_orbit_rot).normal();
  const float trialVertical = (trial * orbit_rest_direction())
                                .normal()
                                .dot(cGLOBAL_VEC_UP);
  if (math::fabsf(trialVertical) <= maxVertical) {
    m_orbit_rot = trial;
    return;
  }

  const float sign = angle > 0.0f ? 1.0f : -1.0f;
  float lo = 0.0f;
  float hi = math::fabsf(angle);
  for (int i = 0; i < 16; i++) {
    const float mid = (lo + hi) * 0.5f;
    trial = (math::quat(camRight, sign * mid) * m_orbit_rot).normal();
    const float v = (trial * orbit_rest_direction()).normal().dot(cGLOBAL_VEC_UP);
    if (math::fabsf(v) <= maxVertical) {
      lo = mid;
    } else {
      hi = mid;
    }
  }

  if (lo > 1e-8f) {
    m_orbit_rot =
      (math::quat(camRight, sign * lo) * m_orbit_rot).normal();
  }
}

void
cam_ball_ctl::start_ball_camera()
{
  ASSERT(m_camera != NULL);
  sync_from_camera();
  ball_enabled = true;
}

void
cam_ball_ctl::stop_ball_camera()
{
  ball_enabled = false;
  orbit_skip_frame_delta = false;
}

void
cam_ball_ctl::orbit_by_pixel_delta(const float mouseDeltaX,
                                   const float mouseDeltaY)
{
  if (m_camera == NULL) {
    return;
  }

  if (math::fabsf(mouseDeltaX) < 1e-8f && math::fabsf(mouseDeltaY) < 1e-8f) {
    return;
  }

  const float sens = 0.0045f * rotation_speed;

  if (math::fabsf(mouseDeltaX) > 1e-8f) {
    m_orbit_rot =
      (math::quat(cGLOBAL_VEC_UP, -mouseDeltaX * sens) * m_orbit_rot).normal();
  }

  apply_vertical_orbit(mouseDeltaY, sens);
  apply_orbit_to_camera();
}

void
cam_ball_ctl::update(const float dt)
{
  if (m_camera == NULL || !ball_enabled) {
    return;
  }

  const math::vec2 mpos = math::vec2(input::mouse::mx, input::mouse::my);
  const float mouseDeltaX = mpos.x - last_mouse_pos.x;
  const float mouseDeltaY = mpos.y - last_mouse_pos.y;
  last_mouse_pos = mpos;
  orbit_by_pixel_delta(mouseDeltaX, mouseDeltaY);
}

}
