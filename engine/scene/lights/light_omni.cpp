#include "./light_omni.h"

namespace scene {

void
setup_omni_shadow_face(::scene::camera* cam,
                       int face,
                       const math::vec3& pos,
                       float znear,
                       float zfar)
{
  if (cam == NULL) {
    return;
  }

  math::vec3 target = pos;
  math::vec3 up = cGLOBAL_VEC_UP;

  switch (face) {
    case 0: {
      target = pos + math::vec3(1.0f, 0.0f, 0.0f);
      up = math::vec3(0.0f, -1.0f, 0.0f);
    } break;
    case 1: {
      target = pos + math::vec3(-1.0f, 0.0f, 0.0f);
      up = math::vec3(0.0f, -1.0f, 0.0f);
    } break;
    case 2: {
      target = pos + math::vec3(0.0f, 1.0f, 0.0f);
      up = math::vec3(0.0f, 0.0f, 1.0f);
    } break;
    case 3: {
      target = pos + math::vec3(0.0f, -1.0f, 0.0f);
      up = math::vec3(0.0f, 0.0f, -1.0f);
    } break;
    case 4: {
      target = pos + math::vec3(0.0f, 0.0f, 1.0f);
      up = math::vec3(0.0f, -1.0f, 0.0f);
    } break;
    case 5: {
      target = pos + math::vec3(0.0f, 0.0f, -1.0f);
      up = math::vec3(0.0f, -1.0f, 0.0f);
    } break;
    default: {
      return;
    }
  }

  cam->set_pos(pos);
  cam->set_look_at(target);
  cam->projection_type = ::scene::camera::CAM_PROJ_PERSP;
  cam->fov = 90.0f;
  cam->aspect = 1.0f;
  cam->znear = znear;
  cam->zfar = zfar;
  cam->recompute_projection_mat4(cam->aspect);
  cam->recompute_basis_vectors();
  cam->recompute_view_mat4();
}

void
omni_face_viewport(int face, int& outX, int& outY, int& outW, int& outH)
{
  outW = LIGHT_OMNI_FACE_SIZE;
  outH = LIGHT_OMNI_FACE_SIZE;
  outX = face * LIGHT_OMNI_FACE_SIZE;
  outY = 0;
}

} // namespace scene
