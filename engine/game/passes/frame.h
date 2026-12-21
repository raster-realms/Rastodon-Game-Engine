#ifndef ENGINE_GAME_PASSES_FRAME_H_
#define ENGINE_GAME_PASSES_FRAME_H_

#include "../../math.h"
#include "../../structs.h"

namespace gl {
class texture;
}
namespace scene {
class scene;
}

// how the lit picture gets its brightness and colour
struct render_look
{
  float lambert_scale;
  float ambient_light;
  float bloom_intensity;
  float exposure;
  float gamma;
};

// One frame on its way through the render passes: what is drawn, the camera,
// and the pictures one pass leaves for the next.
struct render_frame_state
{
  render_frame_state(::scene::scene* scn_, float dt_, float t_);

  ::scene::scene* scn;
  float dt, t;

  // Filled by begin_screen, the uniforms point into them: viewMatrix,
  // projectionMatrix, viewProjectionInverse, view_cam_pos and view_cam_dir.
  render_look look;
  math::mat4 view, proj, view_proj_inverse;
  math::vec3 cam_pos, cam_dir;
  structs::hashmap<structs::string, structs::triple<float*, int, int>> uniforms;

  // The picture so far: what the gbuffer glows, then the lights on it, and after
  // compose the finished one.
  gl::texture* picture;

private:
  render_frame_state(const render_frame_state&);
  render_frame_state& operator=(const render_frame_state&);
};

#endif
