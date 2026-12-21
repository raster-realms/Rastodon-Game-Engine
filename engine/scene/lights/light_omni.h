#ifndef ENGINE_SCENE_LIGHT_OMNI_H_
#define ENGINE_SCENE_LIGHT_OMNI_H_

#include "../../math.h"
#include "../camera/camera.h"

namespace scene {

static const int LIGHT_OMNI_FACE_COUNT = 6;
static const int LIGHT_OMNI_FACE_SIZE = 512;

void setup_omni_shadow_face(::scene::camera* cam,
                            int face,
                            const math::vec3& pos,
                            float znear,
                            float zfar);

void omni_face_viewport(int face, int& outX, int& outY, int& outW, int& outH);

} // namespace scene

#endif
