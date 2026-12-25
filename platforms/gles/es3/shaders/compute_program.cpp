#include <platforms/gles/common/shaders/compute_program.h>

#include <platforms/gles/common/shaders/shader.h>
#include <platforms/gles/common/shaders/shadercode.h>

namespace gl {

compute_program::compute_program()
  : m_program(0)
{}

compute_program::compute_program(const structs::string& shaderFilePath)
  : m_program(0)
{
  load(shaderFilePath);
}

compute_program::~compute_program()
{
  release();
}

void
compute_program::release()
{
  if (m_program != 0) {
    glDeleteProgram(m_program);
    m_program = 0;
  }
}

bool
compute_program::load(const structs::string& shaderFilePath)
{
  release();
  m_shader_path = shaderFilePath;

  structs::string src =
    shader_code::load_source_with_includes(shaderFilePath);
  if (src.getLength() <= 0) {
    platf::log("Failed to load compute shader source.",
               platf::log_type::ERROR);
    return false;
  }

  structs::string full = structs::string(
    "#version 430 core\n"
    "#extension GL_ARB_compute_shader : enable\n");
  full += src;

  GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
  if (shader == 0) {
    return false;
  }

  const GLchar* code = full.cstr();
  GLint len = (GLint)full.getLength();
  glShaderSource(shader, 1, &code, &len);
  glCompileShader(shader);

  if (!shader::check_shader_load_status(
        shader, GL_COMPILE_STATUS, false, "Compute shader compile failed:")) {
    glDeleteShader(shader);
    return false;
  }

  m_program = glCreateProgram();
  glAttachShader(m_program, shader);
  glLinkProgram(m_program);
  glDeleteShader(shader);

  if (!shader::check_shader_load_status(
        m_program, GL_LINK_STATUS, true, "Compute shader link failed:")) {
    release();
    return false;
  }
  return true;
}

void
compute_program::use() const
{
  if (m_program != 0) {
    glUseProgram(m_program);
  }
}

void
compute_program::dispatch(uint32 gx, uint32 gy, uint32 gz) const
{
  glDispatchCompute(gx, gy, gz);
  glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT |
                  GL_TEXTURE_FETCH_BARRIER_BIT);
}

GLint
compute_program::uniform_location(const char* name) const
{
  if (m_program == 0 || name == NULL) {
    return -1;
  }
  return glGetUniformLocation(m_program, name);
}

void
compute_program::uniform1i(GLint loc, int v) const
{
  if (loc >= 0) {
    glUniform1i(loc, v);
  }
}

void
compute_program::uniform1f(GLint loc, float v) const
{
  if (loc >= 0) {
    glUniform1f(loc, v);
  }
}

void
compute_program::uniform3f(GLint loc, const math::vec3& v) const
{
  if (loc >= 0) {
    glUniform3f(loc, v.x, v.y, v.z);
  }
}

void
compute_program::uniform4f(GLint loc, const math::vec4& v) const
{
  if (loc >= 0) {
    glUniform4f(loc, v.x, v.y, v.z, v.w);
  }
}

void
compute_program::uniform16f(GLint loc, const math::mat4& m) const
{
  if (loc >= 0) {
    gl::shader::uniform16f((_size)loc, m, false);
  }
}

void
compute_program::bind_texture(GLint loc, GLuint texId, int unit) const
{
  if (loc >= 0) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texId);
    glUniform1i(loc, unit);
  }
}

void
compute_program::bind_image(GLint unit,
                            GLuint texId,
                            GLenum access,
                            GLenum format) const
{
  glBindImageTexture((GLuint)unit, texId, 0, GL_TRUE, 0, access, format);
}

} // namespace gl
