#include "engine/macros.h"
#include "engine/res.h"

#include <platforms/gles/common/shaders/shader.h>

namespace gl {

shader::shader(const structs::string& shadname,
               gl::shader_program* renderprogram,
               gl::shader_program* shadowprogram,
               gl::shader_program* skinned_renderprogram,
               gl::shader_program* skinned_shadowprogram)
  : name(shadname)
  , internal(shadname.getLength() >= 2 && shadname.cstr()[0] == '_' &&
             shadname.cstr()[1] == '_')
  , m_active_program(NULL)
  , m_is_for_instanced_rendering(false)
{
  m_programs.resize(gl::shader_program::PROGRAM_TYPES_COUNT);
  m_skinned_programs.resize(gl::shader_program::PROGRAM_TYPES_COUNT);
  m_programs[gl::shader_program::PROGRAM_RENDERPASS] = renderprogram;
  m_programs[gl::shader_program::PROGRAM_SHADOWPASS] = shadowprogram;
  m_skinned_programs[gl::shader_program::PROGRAM_RENDERPASS] =
    skinned_renderprogram;
  m_skinned_programs[gl::shader_program::PROGRAM_SHADOWPASS] =
    skinned_shadowprogram;
  m_active_program = m_programs[gl::shader_program::PROGRAM_RENDERPASS];

  ASSERT(shadowprogram == NULL ||
         shadowprogram->m_vertcode->is_for_instanced_rendering ==
         renderprogram->m_vertcode->is_for_instanced_rendering);
  ASSERT(skinned_shadowprogram == NULL || skinned_renderprogram == NULL ||
         skinned_shadowprogram->m_vertcode->is_for_instanced_rendering ==
         skinned_renderprogram->m_vertcode->is_for_instanced_rendering);
  m_is_for_instanced_rendering =
    renderprogram->m_vertcode->is_for_instanced_rendering;
}

bool
shader::has_skinned_program() const
{
  return m_skinned_programs[gl::shader_program::PROGRAM_RENDERPASS] != NULL;
}

bool
shader::is_for_instanced_rendering(bool skinned)
{
  if (skinned &&
      m_skinned_programs[gl::shader_program::PROGRAM_RENDERPASS] != NULL) {
    return m_skinned_programs[gl::shader_program::PROGRAM_RENDERPASS]
      ->m_vertcode->is_for_instanced_rendering;
  }
  return m_is_for_instanced_rendering;
}

shader::~shader() {}

void
shader::reload()
{
  for (int i = 0; i < m_programs.size(); ++i) {
    if (m_programs[i] != NULL) {
      m_programs[i]->reload(true);
    }
    if (m_skinned_programs[i] != NULL) {
      m_skinned_programs[i]->reload(true);
    }
  }
}

// static methods
bool
shader::check_shader_load_status(GLuint shader,
                                 GLuint flag,
                                 bool isprogram,
                                 const char* errorprefix)
{
  GLint success = 0;
  GLchar error[1024] = { 0 };

  if (isprogram)
    glGetProgramiv(shader, flag, &success);
  else
    glGetShaderiv(shader, flag, &success);

  if (success == GL_FALSE) {
    if (isprogram)
      glGetProgramInfoLog(shader, sizeof(error), NULL, error);
    else
      glGetShaderInfoLog(shader, sizeof(error), NULL, error);
    mLOG(platf::log_type::ERROR, "%s: %s", errorprefix, error);
    if (!isprogram) {
      log_source_around_errors(shader, error);
    }
  }
  return success != GL_FALSE;
}

// The composed source (includes and defines expanded) is what the driver's
// line numbers refer to, so print the lines around each reported error.
// Driver formats: "0(422) : error ..." (NVIDIA) and "ERROR: 0:422: ..." (others).
void
shader::log_source_around_errors(GLuint shader, const char* errors)
{
  GLint len = 0;
  glGetShaderiv(shader, GL_SHADER_SOURCE_LENGTH, &len);
  if (len <= 1 || errors == NULL) {
    return;
  }
  char* src = new char[len];
  glGetShaderSource(shader, len, NULL, src);

  int reported = 0;
  for (const char* e = errors; *e != '\0' && reported < 4; ++e) {
    int line = 0;
    if ((e[0] == '0' && e[1] == '(' && sscanf(e + 2, "%d", &line) == 1) ||
        (e[0] == '0' && e[1] == ':' && sscanf(e + 2, "%d", &line) == 1)) {
      ++reported;
      // walk the source to lines [line - 3, line + 2]
      int cur = 1;
      const char* p = src;
      while (*p != '\0') {
        const char* eol = p;
        while (*eol != '\0' && *eol != '\n') {
          ++eol;
        }
        if (cur >= line - 3 && cur <= line + 2) {
          char buf[200];
          const int n = (int)(eol - p) < 180 ? (int)(eol - p) : 180;
          platf::snprintf(buf, sizeof(buf), "%s%5d | %.*s", cur == line ? ">" : " ", cur, n, p);
          mLOG(platf::log_type::ERROR, "%s", buf);
        }
        if (*eol == '\0' || cur > line + 2) {
          break;
        }
        p = eol + 1;
        ++cur;
      }
      while (*e != '\0' && *e != '\n') {
        ++e;
      }
      if (*e == '\0') {
        break;
      }
    }
  }
  delete[] src;
}
}