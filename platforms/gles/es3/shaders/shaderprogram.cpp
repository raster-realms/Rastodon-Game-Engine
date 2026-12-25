#include <platforms/gles/common/shaders/shaderprogram.h>

#include <engine/rend/texture.h>

#include "engine/physics/clock.h"
#include <platforms/gles/common/shaders/gl_uniform.h>
#include <platforms/gles/common/shaders/shader.h>
#include <platforms/gles/common/texture.h>


namespace gl {

shader_program::shader_program(const structs::string& progname,
                             gl::shader_code* vertcode,
                             gl::shader_code* fragcode)
  : name(progname)
  , m_vertcode(vertcode)
  , m_fragcode(fragcode)
  , id(cNPOS32)
{
  clear_uniform_loc_cache();
  ASSERT(m_vertcode != NULL && m_vertcode->m_shader_type == GL_VERTEX_SHADER);
  ASSERT(m_fragcode != NULL && m_fragcode->m_shader_type == GL_FRAGMENT_SHADER);

  reload(false);
  m_metadata.load_from_program_json(progname.cstr());

  ASSERT(id != cNPOS32)
}

shader_program::~shader_program()
{
  release();
}

void
shader_program::release()
{
  glDetachShader(id, m_vertcode->id);
  glDetachShader(id, m_fragcode->id);

  glDeleteProgram(id);
  id = cNPOS32;
}

void
shader_program::reload(bool reloadShaderCodes)
{
  ASSERT(m_vertcode != NULL && m_vertcode->m_shader_type == GL_VERTEX_SHADER);
  ASSERT(m_fragcode != NULL && m_fragcode->m_shader_type == GL_FRAGMENT_SHADER);

  // reload shader codes
  if (reloadShaderCodes) {
    m_vertcode->reload();
    m_fragcode->reload();
  }

  // clear cache store
  clear_uniform_loc_cache();

  if (id != cNPOS32) {
    release();
  }

  ASSERT(id == cNPOS32);

  // create program
  id = glCreateProgram();

  ASSERT(id != cNPOS32);

  glAttachShader(id, m_vertcode->id);
  glAttachShader(id, m_fragcode->id);

  glLinkProgram(id);
  bool shaderProgramLinkStatus = shader::check_shader_load_status(
    id, GL_LINK_STATUS, true, "Shader program linking failed! ");

  if (!shaderProgramLinkStatus) {
    release();
    return;
  }

  // WebGL draws nothing when samplers of two kinds are at one unit, and a
  // sampler nobody sets is at unit 0: those that aren't 2D start at the last ones
  GLint count = 0;
  GLint unit = texture::MAX_TEXTURE_UNITS - 1;
  glGetProgramiv(id, GL_ACTIVE_UNIFORMS, &count);
  glUseProgram(id);
  uniform_path::set_active_program(id);
  for (GLint i = 0; i < count; ++i) {
    char name[256];
    GLint size = 0;
    GLenum type = 0;
    glGetActiveUniform(id, (GLuint)i, sizeof(name), NULL, &size, &type, name);
    if (type == GL_SAMPLER_3D || type == GL_SAMPLER_2D_ARRAY ||
        type == GL_SAMPLER_CUBE || type == GL_SAMPLER_2D_SHADOW) {
      glUniform1i(glGetUniformLocation(id, name), unit--);
    }
  }
}

void
shader_program::use()
{
  ASSERT(id != cNPOS32);
  if (uniform_path::active_program() != id) {
    glUseProgram(id);
    uniform_path::set_active_program(id);
  }
#ifdef ENV_MODE_DEBUG
  // TODO: get the validation working again!
  /*glValidateProgram(id);
  bool shaderProgramLinkStatus = shader::check_shader_load_status(
    id, GL_VALIDATE_STATUS, true, "Shader program not valid! ");*/
#endif
}

void
shader_program::unuse()
{
  glUseProgram(0);
  uniform_path::set_active_program(0);
}

void
shader_program::uniform2i(_size location, int x, int y)
{
  if (location != cNPOS) {
    uniform_path::uniform2i((GLint)location, x, y);
  }
}

void
shader_program::bind_render_uniforms(const math::mat4* mat4_projection,
                                    const math::mat4* mat4_view,
                                    const math::vec2* vec2_viewport,
                                    const math::vec3* vec3_campos)
{
  ASSERT(mat4_projection != NULL && mat4_view != NULL && vec2_viewport != NULL);

  gl::shader::uniform16f(cached_uniform_loc(UL_PROJECTION, "projectionMatrix"),
                         *mat4_projection,
                         false);
  gl::shader::uniform16f(cached_uniform_loc(UL_VIEW, "viewMatrix"),
                         *mat4_view,
                         false);
  gl::shader::uniform2f(cached_uniform_loc(UL_VIEWPORT, "viewport"),
                        *vec2_viewport);
  gl::shader::uniform3f(cached_uniform_loc(UL_CAMPOS, "campos"), *vec3_campos);
}

void
shader_program::bind_uniforms_floatN(
  const structs::hashmap<structs::string, structs::triple<float*, int, int>>&
    uniformDataToBind)
{
  for (int unif = 0; unif < uniformDataToBind.size(); ++unif) {
    const structs::triple<float*, int, int>& uniformVarData =
      uniformDataToBind.values()[unif];
    const structs::string uniformKey = uniformDataToBind.keys()[unif]; 
    const int cacheKey = uniformVarData.third;
    ASSERT(uniformKey.getLength() > 0 && uniformVarData.first != NULL &&
           uniformVarData.second > 0);
    _size varAddress = cNPOS;
    if (cacheKey == -1) {
      varAddress = get_uniform_locat(uniformKey.cstr());
    } else {
      varAddress = cached_uniform_loc(cacheKey, uniformKey.cstr());
    }
    ASSERT(varAddress != cNPOS);
    float* floatData = uniformVarData.first;
    switch (uniformVarData.second) {
      case 2: {
        gl::shader::uniform2f(varAddress, floatData[0], floatData[1]);
      } break;
      case 3: {
        gl::shader::uniform3f(
          varAddress, floatData[0], floatData[1], floatData[2]);
      } break;
      case 4: {
        gl::shader::uniform4f(
          varAddress, floatData[0], floatData[1], floatData[2], floatData[3]);
      } break;
      case 16: {
        gl::shader::uniform16f(varAddress, floatData, false);
      } break;
      default:
        ASSERT(false);
        break;
    }
  }
}

void
shader_program::bind_clock()
{
  gl::shader::uniform1f(cached_uniform_loc(UL_T, "t"), physics::clock::global.t);
  gl::shader::uniform1f(cached_uniform_loc(UL_DT, "dt"),
                        physics::clock::global.dt);
}

bool
shader_program::reload()
{
  reload(false);
  m_metadata.load_from_program_json(name.cstr());
  return id != cNPOS32;
}

void
shader_program::bind()
{
  use();
}

void
shader_program::bind_render_uniforms(const math::mat4& projection,
                                    const math::mat4& view,
                                    const math::vec3& campos,
                                    const math::vec4& viewport)
{
  math::vec2 vp(viewport.x, viewport.y);
  bind_render_uniforms(&projection, &view, &vp, &campos);
}

_size
shader_program::uniform_location(const char* name)
{
  return (_size)get_uniform_locat(name);
}

void
shader_program::uniform1i(_size location, int value)
{
  gl::shader::uniform1i(location, value);
}

void
shader_program::uniform1f(_size location, float value)
{
  gl::shader::uniform1f(location, value);
}

void
shader_program::uniform2f(_size location, float x, float y)
{
  gl::shader::uniform2f(location, x, y);
}

void
shader_program::uniform3f(_size location, const math::vec3& vec)
{
  gl::shader::uniform3f(location, vec);
}

void
shader_program::uniform4f(_size location, const math::vec4& vec)
{
  gl::shader::uniform4f(location, vec);
}

void
shader_program::uniform9f(_size location, const math::mat3& mat, bool transposed)
{
  gl::shader::uniform9f(location, mat, transposed);
}

void
shader_program::uniform16f(_size location, const math::mat4& mat, bool transposed)
{
  gl::shader::uniform16f(location, mat, transposed);
}

void
shader_program::bind_texture(_size location, rend::texture_ifc* texture, int unit)
{
  if (texture == NULL || location == cNPOS) {
    return;
  }
  texture->bind((unsigned int)unit);
  gl::shader::uniform1i(location, unit);
}

void
shader_program::bind_texture(_size location, rend::TextureHandle texture, int unit)
{
  if (location == cNPOS) {
    return;
  }
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(GL_TEXTURE_2D, texture);
  gl::shader::uniform1i(location, unit);
}

GLuint
shader_program::get_uniform_locat(const char* varname)
{
  return glGetUniformLocation(id, varname);
}

void
shader_program::clear_uniform_loc_cache()
{
  for (int i = 0; i < UL_UNIFORM_LOC_CACHE_SIZE; ++i) {
    m_uniform_loc_cache[i] = -1;
  }
}

GLuint
shader_program::cached_uniform_loc(int slot, const char* varname)
{
  if (slot < 0 || slot >= UL_UNIFORM_LOC_CACHE_SIZE) {
    return get_uniform_locat(varname);
  }
  GLint& loc = m_uniform_loc_cache[slot];
  if (loc < 0) {
    loc = glGetUniformLocation(id, varname);
  }
  return (GLuint)loc;
}

} // namespace gl