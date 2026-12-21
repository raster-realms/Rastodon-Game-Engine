#ifndef ENGINE_GL_SHADER_H_
#define ENGINE_GL_SHADER_H_

#include <GL/glew.h>

#include "engine/ext.h"
#include "engine/math.h"
#include "engine/platf.h"
#include "engine/structs.h"

#include "./gl_uniform.h"
#include "./shaderprogram.h"

namespace gl {

#define VALIDAT_UNIF_INDEX(ind)                                                \
  if (ind == GL_INVALID_INDEX || ind == cNPOS)                                 \
    return;
// #define VALIDAT_UNIF_INDEX(ind) ASSERT(ind != GL_INVALID_INDEX && ind !=
// cNPOS); #define VALIDAT_UNIF_INDEX(ind)

class shader
{
public:
  static bool check_shader_load_status(GLuint shader,
                                       GLuint flag,
                                       bool isprogram,
                                       const char* errorprefix);
  // prints the composed source around each line a compile error names
  static void log_source_around_errors(GLuint shader, const char* errors);

  // int 1
  inline static void uniform1i(const _size ind, const int value)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform1i((GLint)ind, (GLint)value);
  }
  // float 1
  inline static void uniform1f(const _size ind, const float value)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform1f((GLint)ind, value);
  }
  // float 2
  inline static void uniform2f(const _size ind, const float x, const float y)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform2f((GLint)ind, x, y);
  }
  inline static void uniform2f(const _size ind, const math::vec2& vec)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform2f((GLint)ind, vec.x, vec.y);
  }
  // float 3
  inline static void uniform3f(const _size ind,
                               const float x,
                               const float y,
                               const float z)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform3f((GLint)ind, x, y, z);
  }
  inline static void uniform3f(const _size ind, const math::vec3& vec)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform3f((GLint)ind, vec.x, vec.y, vec.z);
  }
  // float 4
  inline static void uniform4f(const _size ind,
                               const float x,
                               const float y,
                               const float z,
                               const float w)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform4f((GLint)ind, x, y, z, w);
  }
  inline static void uniform4f(const _size ind, const math::vec4& vec)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform4f((GLint)ind, vec.x, vec.y, vec.z, vec.w);
  }
  inline static void uniform4f(const _size ind, const math::quat& quat)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform4f((GLint)ind, quat.x, quat.y, quat.z, quat.w);
  }
  // an array of count vec4s, the uniform of its first
  inline static void uniform4fxN(const _size ind,
                                 const int count,
                                 const float* values)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform4fv((GLint)ind, (GLsizei)count, values);
  }
  // float 9
  inline static void uniform9f(const _size ind,
                               const math::mat3& mat,
                               const bool transpose)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform_matrix3fv(
      (GLint)ind, 1, transpose ? GL_TRUE : GL_FALSE, &mat.e00);
  }

  // float 16
  inline static void uniform16f(const _size ind,
                                const float* data,
                                const bool transpose = false)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform_matrix4fv(
      (GLint)ind, 1, transpose ? GL_TRUE : GL_FALSE, data);
  }
  inline static void uniform16f(const _size ind,
                                const math::mat4& mat,
                                const bool transpose = false)
  {
    VALIDAT_UNIF_INDEX(ind);
    uniform_path::uniform_matrix4fv(
      (GLint)ind, 1, transpose ? GL_TRUE : GL_FALSE, &mat.e00);
  }
  // float 16 x N
  inline static void uniform16fxN(const _size ind,
                                  const math::mat4* mats,
                                  const unsigned int N,
                                  const bool transpose)
  {
    VALIDAT_UNIF_INDEX(ind);
    if (N == 0) {
      return;
    }
    const GLint loc = (GLint)ind;
    if (loc < 0) {
      return;
    }
    uniform_path::uniform_matrix4fv(
      loc, (GLsizei)N, transpose ? GL_TRUE : GL_FALSE, &mats[0].e00);
  }
  // texture samplers
  inline static void texsampler(const _size ind, const int value)
  {
    VALIDAT_UNIF_INDEX(ind != GL_INVALID_INDEX);
    uniform_path::uniform1i((GLint)ind, value);
  }

  shader(const structs::string& shadname,
         gl::shader_program* renderprogram,
         gl::shader_program* shadowprogram = NULL,
         gl::shader_program* skinned_renderprogram = NULL,
         gl::shader_program* skinned_shadowprogram = NULL);
  virtual ~shader();

  structs::string name;
  bool internal;

  void reload();

  bool is_for_instanced_rendering(bool skinned = false);
  bool has_skinned_program() const;

  // virtual void bind_standart_uniforms();
  inline gl::shader_program* active_program() const { return m_active_program; }
  inline void set_active_program(
    const gl::shader_program::program_type programtype,
    const bool skinned = false)
  {
    gl::shader_program* prog = m_programs[programtype];
    if (skinned && m_skinned_programs[programtype] != NULL) {
      prog = m_skinned_programs[programtype];
    }
    m_active_program = prog;
  }

  inline GLuint cached_uniform_loc(int slot, const char* varname)
  {
    ASSERT(m_active_program != NULL);
    return m_active_program->cached_uniform_loc(slot, varname);
  }

  // get uniform location
  inline GLuint get_uniform_locat(const char* varname)
  {
    ASSERT(m_active_program != NULL);
    return m_active_program->get_uniform_locat(varname);
  }

  // program variables
  inline const GLuint get_program_attr_index(
    const structs::string& attrName) const
  {
    ASSERT(m_active_program != NULL);
    return m_active_program->get_program_attr_index(attrName);
  }

  // shadow program
  inline bool has_shadow_program() const
  {
    return m_programs[gl::shader_program::PROGRAM_SHADOWPASS] != NULL;
  }

  const structs::list<gl::shader_program*>& programs_list() const
  {
    return m_programs;
  }

private:
  // shader programs
  structs::list<gl::shader_program*> m_programs;
  structs::list<gl::shader_program*> m_skinned_programs;
  gl::shader_program* m_active_program;

  bool m_is_for_instanced_rendering;
};

}

#undef VALIDAT_UNIF_INDEX

#endif
/*
#define mSET_SHADER_BEGIN(shader, stn) {\
static _size vars_cache[stn];\
static bool inited_= false;\
static gl::shader* last_shad_= NULL;\
gl::shader* shad_= shader;\
if(!inited_){ inited_= true; init_size_arr(vars_cache, stn); }

#define mSET_SHADER_END() last_shad_= shad_; }

#define mSET_SHADER_UNIFORM(T, cacheid, varname, value) \
if(shad_ != last_shad_ || vars_cache[cacheid] == cNPOS) { vars_cache[cacheid] =
shad_->get_uniform##T##_locat(varname); }\
shad_->uniform##T(vars_cache[cacheid], value);

#define mSET_SHADER_UNIFORM_16f(cacheid, varname, value, trans) \
if(shad_ != last_shad_ || vars_cache[cacheid] == cNPOS) { vars_cache[cacheid] =
shad_->get_uniform16f_locat(varname); }\ shad_->uniform16f(vars_cache[cacheid],
value, trans);

#define mSET_SHADER_UNIFORM_16fxN(cacheid, varname, value, N, trans) \
if(shad_ != last_shad_ || vars_cache[cacheid] == cNPOS) { vars_cache[cacheid] =
shad_->get_uniform16fxN_locat(varname); }\
shad_->uniform16fxN(vars_cache[cacheid], value, N, trans);

#define mSET_SHADER_TEXSAMPLER(cacheid, varname, value) \
if(shad_ != last_shad_ || vars_cache[cacheid] == cNPOS) { vars_cache[cacheid] =
shad_->get_texsampler_locat(varname); }\ shad_->texsampler(vars_cache[cacheid],
value);
*/