#include "./camera.h"
#include "./cameractl.h"

namespace scene {

void
camera::common_constr(const math::vec3& campos)
{
  // initial projection matrix compute
  m_projection_mat = math::mat4(fov, aspect, znear, zfar);
  set_pos(campos);

  // set default directions and look at
  m_look_at = m_pos + cGLOBAL_VEC_FORWARD;
  m_view_mat.identity();
}

camera::camera()
  : //: active_ctl(NULL)
    // ,
  fov(90)
  , aspect(4.0f / 3.0f)
  , znear(0.1f)
  , zfar(1000.0f)
  , ortho_half_w(0.0f)
  , ortho_half_h(0.0f)
  , projection_type(cam_proj_type::CAM_PROJ_PERSP)
  , cull_type(CAM_CULL_AUTO)
  , m_recompute_view_mat(true)
  , m_matrices_locked(false)
{
  common_constr(cVEC_ONE);
}

camera::camera(const math::vec3& pos,
               float fov,
               float aspect,
               float zNear,
               float zFar,
               cam_proj_type projType)
  : fov(fov)
  , aspect(aspect)
  , znear(zNear)
  , zfar(zFar)
  , ortho_half_w(0.0f)
  , ortho_half_h(0.0f)
  , projection_type(projType)
  , cull_type(CAM_CULL_AUTO)
  , m_recompute_view_mat(true)
  , m_matrices_locked(false)
{
  common_constr(pos);
}

camera::camera(const camera& oth)
  : fov(oth.fov)
  , aspect(oth.aspect)
  , znear(oth.znear)
  , zfar(oth.zfar)
  , ortho_half_w(oth.ortho_half_w)
  , ortho_half_h(oth.ortho_half_h)
  , projection_type(oth.projection_type)
  , cull_type(oth.cull_type)
  , m_recompute_view_mat(oth.m_recompute_view_mat)
{
}

camera::~camera() {}

const math::mat4
camera::get_view_mat4()
{
  if (m_recompute_view_mat && !m_matrices_locked) {
    recompute_view_mat4();
  }
  return m_view_mat;
}
const math::mat4
camera::get_projection_mat4() const
{
  return m_projection_mat;
}
const math::mat4
camera::get_projection_view_mat4()
{
  if (m_recompute_view_mat && !m_matrices_locked) {
    recompute_view_mat4();
  }
  return m_projection_mat * m_view_mat;
}

void
camera::set_pos(const math::vec3& newpos)
{
  m_pos = newpos;
  m_recompute_view_mat = true;
}

void
camera::set_look_at(const math::vec3& lookAt)
{
  m_look_at = lookAt;
  m_recompute_view_mat = true;
}

static math::vec3
camera_basis_right(const math::vec3& viewDir)
{
  math::vec3 r_ = viewDir.cross(cGLOBAL_VEC_UP);
  if (r_.length2() < 1e-8f) {
    r_ = viewDir.cross(cGLOBAL_VEC_SIDE);
    if (r_.length2() < 1e-8f) {
      r_ = cGLOBAL_VEC_SIDE;
    }
  }
  return r_.normal();
}

void
camera::recompute_basis_vectors()
{
  math::vec3 d_ = (m_look_at - m_pos).normal();
  math::vec3 r_ = camera_basis_right(d_);
  math::vec3 u_ = r_.cross(d_).normal();

  m_up = u_;
  m_dir = d_;
  m_right = r_;
  m_recompute_view_mat = true;
}

void
camera::recompute_view_mat4()
{
  math::vec3 d_ = (m_look_at - m_pos).normal();
  math::vec3 r_ = camera_basis_right(d_);
  math::vec3 u_ = r_.cross(d_).normal();

  m_up = u_;
  m_dir = d_;
  m_right = r_;
  m_view_mat.identity();
  m_view_mat.right() = r_;
  m_view_mat.dir() = -d_;
  m_view_mat.up() = u_;
  m_view_mat = m_view_mat.transpose();
  /*
  m_view_mat.e00 = r_.x; m_view_mat.e01 = r_.y;
  m_view_mat.e02 = r_.z; m_view_mat.e03 = 1.0f;

  m_view_mat.e20 = -d_.x; m_view_mat.e21 = -d_.y;
  m_view_mat.e22 = -d_.z; m_view_mat.e23 = 1.0f;

  m_view_mat.e10 = u_.x; m_view_mat.e11 = u_.y;
  m_view_mat.e12 = u_.z; m_view_mat.e13 = 1.0f;

  m_view_mat.e30 = 0.0f; m_view_mat.e31 = 0.0f;
  m_view_mat.e32 = 0.0f; m_view_mat.e33 = 1.0f;
  */
  // TODO: could further optimize
  math::mat4 transl_ = math::mat4(1.0f);
  transl_.setPos(-m_pos);
  m_view_mat = m_view_mat * transl_;

  m_recompute_view_mat = false;
}

void
camera::recompute_projection_mat4(const float aspct)
{
  if (aspect > 0.0f) {
    aspect = aspct;
  }
  switch (projection_type) {
    case CAM_PROJ_PERSP: {
      m_projection_mat = math::mat4(fov, aspect, znear, zfar);
    } break;
    case CAM_PROJ_ORTHO: {
      if (ortho_half_h > 0.0f) {
        const float halfW =
          ortho_half_w > 0.0f ? ortho_half_w : ortho_half_h * aspect;
        const float halfH = ortho_half_h;
        m_projection_mat =
          math::mat4(-halfW, halfW, -halfH, halfH, znear, zfar);
      } else {
        const float focusDistance = (m_pos - m_look_at).length();
        const float top =
          math::fast_tan(cDEG2RAD * fov * 0.5f) * focusDistance;
        m_projection_mat =
          math::mat4(-top * aspect, top * aspect, -top, top, -znear, zfar);
      }
    } break;
    default:
      ASSERT(false);
      break;
  }
}

void
camera::set_ortho_projection_mat4(float left,
                                  float right,
                                  float bottom,
                                  float top,
                                  float nearZ,
                                  float farZ)
{
  m_projection_mat = math::mat4(left, right, bottom, top, nearZ, farZ);
  projection_type = CAM_PROJ_ORTHO;
}

void
camera::set_projection_mat4(const math::mat4& proj)
{
  m_projection_mat = proj;
}

void
camera::set_view_mat4(const math::mat4& view)
{
  m_view_mat = view;
  m_recompute_view_mat = false;
}

void
camera::lock_matrices(bool locked)
{
  m_matrices_locked = locked;
}

}