#ifndef ENGINE_GAME_RENDER_PASS_H_
#define ENGINE_GAME_RENDER_PASS_H_

#include "../macros.h"
#include "./passes/frame.h"

namespace gl {
class shader;
}
class deferred_render_ctx;

// The code a game has for a pass of its own, see deferred_render_ctx::add_pass
// and render_pipeline.h.
class render_pass_ifc
{
public:
  virtual ~render_pass_ifc() {}

  // the textures of the pipeline are there
  virtual void init(deferred_render_ctx* ctx) {}
  // before they go
  virtual void uninit() {}

  // Its turn in the frame. With a shader in the pipeline file that one is drawn
  // next, if this returns true.
  virtual bool run(render_frame_state& frame) { return true; }
  // What the shader needs besides the file: it is in use, and the texture units
  // from free_unit on are not taken.
  virtual void bind(gl::shader* shader, int free_unit) {}
};

#endif
