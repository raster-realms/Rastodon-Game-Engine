#ifndef REND_BACKENDS_GL_SHADERS_COMPUTE_PROGRAM_H_
#define REND_BACKENDS_GL_SHADERS_COMPUTE_PROGRAM_H_

#include <GL/glew.h>

#include "engine/math.h"
#include "engine/platf.h"
#include "engine/structs/string.h"

namespace gl {

class compute_program
{
public:
  compute_program();
  explicit compute_program(const structs::string& shaderFilePath);
  ~compute_program();

  bool load(const structs::string& shaderFilePath);
  void release();
  bool is_valid() const { return m_program != 0; }

  void use() const;
  void dispatch(uint32 gx, uint32 gy, uint32 gz) const;

  GLint uniform_location(const char* name) const;
  void uniform1i(GLint loc, int v) const;
  void uniform1f(GLint loc, float v) const;
  void uniform3f(GLint loc, const math::vec3& v) const;
  void uniform4f(GLint loc, const math::vec4& v) const;
  void uniform16f(GLint loc, const math::mat4& m) const;
  void bind_texture(GLint loc, GLuint texId, int unit) const;
  void bind_image(GLint unit,
                  GLuint texId,
                  GLenum access,
                  GLenum format) const;

private:
  GLuint m_program;
  structs::string m_shader_path;
};

} // namespace gl

#endif
