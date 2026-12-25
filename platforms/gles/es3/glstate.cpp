#include <platforms/gles/common/glstate.h>

#include "engine/ext.h"

namespace gl {

static reset_drawing_callback_fn s_reset_drawing_callback = NULL;

void
set_reset_drawing_callback(reset_drawing_callback_fn fn)
{
  s_reset_drawing_callback = fn;
}

void
state_snapshot::save()
{
  glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo);
  glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFbo);
  glGetIntegerv(GL_VIEWPORT, viewport);
  blend = glIsEnabled(GL_BLEND);
  glGetIntegerv(GL_BLEND_SRC_RGB, &blendSrcRgb);
  glGetIntegerv(GL_BLEND_DST_RGB, &blendDstRgb);
  glGetIntegerv(GL_BLEND_SRC_ALPHA, &blendSrcAlpha);
  glGetIntegerv(GL_BLEND_DST_ALPHA, &blendDstAlpha);
  depthTest = glIsEnabled(GL_DEPTH_TEST);
  glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
  glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
  cullFace = glIsEnabled(GL_CULL_FACE);
  glGetIntegerv(GL_CULL_FACE_MODE, &cullFaceMode);
  glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColor);
  glGetIntegerv(GL_DRAW_BUFFER, &drawBuffer);
}

void
state_snapshot::restore() const
{
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, drawFbo);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, readFbo);
  glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);

  if (blend) {
    glEnable(GL_BLEND);
  } else {
    glDisable(GL_BLEND);
  }
  glBlendFuncSeparate((GLenum)blendSrcRgb,
                      (GLenum)blendDstRgb,
                      (GLenum)blendSrcAlpha,
                      (GLenum)blendDstAlpha);

  if (depthTest) {
    glEnable(GL_DEPTH_TEST);
  } else {
    glDisable(GL_DEPTH_TEST);
  }
  glDepthFunc((GLenum)depthFunc);
  glDepthMask(depthMask);

  if (cullFace) {
    glEnable(GL_CULL_FACE);
    glCullFace((GLenum)cullFaceMode);
  } else {
    glDisable(GL_CULL_FACE);
  }

  glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);

  if (drawFbo == 0) {
    const GLenum target = (GLenum)drawBuffer;
    glDrawBuffers(1, &target);
  }

  if (s_reset_drawing_callback != NULL) {
    s_reset_drawing_callback();
  }
}

void
finish()
{
  glFinish();
}

}
