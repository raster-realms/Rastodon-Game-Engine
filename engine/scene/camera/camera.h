#ifndef ENGINE_SCENE_CAMERA_H_
#define ENGINE_SCENE_CAMERA_H_

#include "../../math.h"

namespace scene {

class camera_ctl;
class camera
{
public:
  enum cam_proj_type
  {
    CAM_PROJ_PERSP,
    CAM_PROJ_ORTHO
  };
  enum cam_cull_type
  {
    CAM_CULL_AUTO,
    CAM_CULL_BACK,
    CAM_CULL_FRONT,
    CAM_CULL_NONE,
  };

  camera();
  camera(const math::vec3& pos,
         float fov,
         float aspect,
         float zNear,
         float zFar,
         cam_proj_type projType = CAM_PROJ_PERSP);
  camera(const camera& oth);
  virtual ~camera();

  // look at
  inline math::vec3& look_at() { return m_look_at; }
  // position
  inline math::vec3& pos() { return m_pos; }

  const math::mat4 get_view_mat4();
  const math::mat4 get_projection_view_mat4();
  const math::mat4 get_projection_mat4() const;

  void set_pos(const math::vec3& pos);
  void set_look_at(const math::vec3& lookAt);

  void recompute_basis_vectors();
  void recompute_projection_mat4(const float aspect);
  void recompute_view_mat4();
  void set_ortho_projection_mat4(float left,
                                 float right,
                                 float bottom,
                                 float top,
                                 float nearZ,
                                 float farZ);
  void set_projection_mat4(const math::mat4& proj);
  void set_view_mat4(const math::mat4& view);
  void lock_matrices(bool locked);
  inline bool matrices_locked() const { return m_matrices_locked; }

  // void set_camctl(::scene::camera_ctl* ctl);
  //  inline ::scene::camera_ctl* camctl() const { return active_ctl; }

  float fov, aspect, znear, zfar;
  float ortho_half_w;
  float ortho_half_h;
  cam_proj_type projection_type;
  cam_cull_type cull_type;

  inline const math::vec3& up() { return m_up; }
  inline const math::vec3& dir() { return m_dir; }
  inline const math::vec3& right() { return m_right; }

private:
  void common_constr(const math::vec3& campos);

  // projection params
  math::mat4 m_projection_mat;
  math::mat4 m_view_mat;

  // ::scene::camera_ctl* active_ctl;
  math::vec3 m_look_at;
  math::vec3 m_up, m_right, m_dir, m_pos;

  bool m_recompute_view_mat;
  bool m_matrices_locked;
};

}

#endif