#ifndef ENGINE_GL_GLSTATE_H_
#define ENGINE_GL_GLSTATE_H_

#include <GL/glew.h>

namespace gl {

typedef void (*reset_drawing_callback_fn)();
void set_reset_drawing_callback(reset_drawing_callback_fn fn);

struct state_snapshot
{
  GLint drawFbo = 0;
  GLint readFbo = 0;
  GLint viewport[4] = { 0, 0, 0, 0 };
  GLboolean blend = GL_FALSE;
  GLint blendSrcRgb = GL_ONE;
  GLint blendDstRgb = GL_ZERO;
  GLint blendSrcAlpha = GL_ONE;
  GLint blendDstAlpha = GL_ZERO;
  GLboolean depthTest = GL_TRUE;
  GLint depthFunc = GL_LESS;
  GLboolean depthMask = GL_TRUE;
  GLboolean cullFace = GL_FALSE;
  GLint cullFaceMode = GL_BACK;
  GLfloat clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
  GLint drawBuffer = GL_BACK;

  void save();
  void restore() const;
};

void finish();

}

#endif
