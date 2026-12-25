#include <platforms/gles/common/shaders/gl_uniform.h>

#include <engine/rend/rend_api.h>

// GLES 3.0 sets only the uniforms of the program in use
#define glProgramUniform1i(program, ...) glUniform1i(__VA_ARGS__)
#define glProgramUniform1f(program, ...) glUniform1f(__VA_ARGS__)
#define glProgramUniform2i(program, ...) glUniform2i(__VA_ARGS__)
#define glProgramUniform2f(program, ...) glUniform2f(__VA_ARGS__)
#define glProgramUniform3f(program, ...) glUniform3f(__VA_ARGS__)
#define glProgramUniform4f(program, ...) glUniform4f(__VA_ARGS__)
#define glProgramUniform4fv(program, ...) glUniform4fv(__VA_ARGS__)
#define glProgramUniformMatrix3fv(program, ...) glUniformMatrix3fv(__VA_ARGS__)
#define glProgramUniformMatrix4fv(program, ...) glUniformMatrix4fv(__VA_ARGS__)

namespace gl {
namespace uniform_path {

namespace {

GLuint s_active_program = 0;

} // namespace

void
set_active_program(GLuint program)
{
  s_active_program = program;
}

GLuint
active_program()
{
  return s_active_program;
}

bool
use_program_uniform()
{
  return false;
}

void
uniform1i(GLint location, GLint value)
{
  if (location < 0) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniform1i((GLint)s_active_program, location, value);
    return;
  }
  glUniform1i(location, value);
}

void
uniform1f(GLint location, GLfloat value)
{
  if (location < 0) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniform1f((GLint)s_active_program, location, value);
    return;
  }
  glUniform1f(location, value);
}

void
uniform2i(GLint location, GLint x, GLint y)
{
  if (location < 0) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniform2i((GLint)s_active_program, location, x, y);
    return;
  }
  glUniform2i(location, x, y);
}

void
uniform2f(GLint location, GLfloat x, GLfloat y)
{
  if (location < 0) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniform2f((GLint)s_active_program, location, x, y);
    return;
  }
  glUniform2f(location, x, y);
}

void
uniform3f(GLint location, GLfloat x, GLfloat y, GLfloat z)
{
  if (location < 0) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniform3f((GLint)s_active_program, location, x, y, z);
    return;
  }
  glUniform3f(location, x, y, z);
}

void
uniform4f(GLint location, GLfloat x, GLfloat y, GLfloat z, GLfloat w)
{
  if (location < 0) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniform4f((GLint)s_active_program, location, x, y, z, w);
    return;
  }
  glUniform4f(location, x, y, z, w);
}

void
uniform4fv(GLint location, GLsizei count, const GLfloat* value)
{
  if (location < 0 || count <= 0 || value == NULL) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniform4fv((GLint)s_active_program, location, count, value);
    return;
  }
  glUniform4fv(location, count, value);
}

void
uniform_matrix3fv(GLint location,
                  GLsizei count,
                  GLboolean transpose,
                  const GLfloat* value)
{
  if (location < 0 || count <= 0 || value == NULL) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniformMatrix3fv(
      (GLint)s_active_program, location, count, transpose, value);
    return;
  }
  glUniformMatrix3fv(location, count, transpose, value);
}

void
uniform_matrix4fv(GLint location,
                    GLsizei count,
                    GLboolean transpose,
                    const GLfloat* value)
{
  if (location < 0 || count <= 0 || value == NULL) {
    return;
  }
  if (use_program_uniform()) {
    glProgramUniformMatrix4fv(
      (GLint)s_active_program, location, count, transpose, value);
    return;
  }
  glUniformMatrix4fv(location, count, transpose, value);
}

} // namespace uniform_path
} // namespace gl
