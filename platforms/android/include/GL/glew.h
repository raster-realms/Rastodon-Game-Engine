#ifndef RASTODON_ANDROID_GLEW_H_
#define RASTODON_ANDROID_GLEW_H_

// The GL headers of the engine's sources, which include <GL/glew.h>: on Android
// OpenGL ES 3.2's own, and the names of desktop GL those sources mention.

#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>

#ifndef GL_DOUBLE
#define GL_DOUBLE 0x140A
#endif
#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif
#ifndef GL_BGR
#define GL_BGR 0x80E0
#endif
#ifndef GL_DEPTH_COMPONENT32
#define GL_DEPTH_COMPONENT32 0x81A7
#endif
#ifndef GL_DRAW_BUFFER
#define GL_DRAW_BUFFER GL_DRAW_BUFFER0 // (asked for only)
#endif
#ifndef GL_CLAMP
#define GL_CLAMP 0x2900
#endif
#ifndef GL_INTENSITY
#define GL_INTENSITY 0x8049
#endif

#endif
