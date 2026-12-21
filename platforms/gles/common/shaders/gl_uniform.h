#ifndef REND_BACKENDS_GL_SHADERS_GL_UNIFORM_H_
#define REND_BACKENDS_GL_SHADERS_GL_UNIFORM_H_

#include <GL/glew.h>

namespace gl {
namespace uniform_path {

void set_active_program(GLuint program);
GLuint active_program();
bool use_program_uniform();

void uniform1i(GLint location, GLint value);
void uniform1f(GLint location, GLfloat value);
void uniform2i(GLint location, GLint x, GLint y);
void uniform2f(GLint location, GLfloat x, GLfloat y);
void uniform3f(GLint location, GLfloat x, GLfloat y, GLfloat z);
void uniform4f(GLint location, GLfloat x, GLfloat y, GLfloat z, GLfloat w);
// an array of count vec4s, from value
void uniform4fv(GLint location, GLsizei count, const GLfloat* value);
void uniform_matrix3fv(GLint location,
                         GLsizei count,
                         GLboolean transpose,
                         const GLfloat* value);
void uniform_matrix4fv(GLint location,
                         GLsizei count,
                         GLboolean transpose,
                         const GLfloat* value);

} // namespace uniform_path
} // namespace gl

#endif
