#include <platforms/gles/common/shaders/shadercode.h>

#include <engine/rend/shader_source_loader.h>

#include "engine/res.h"
#include <platforms/gles/common/shaders/shader.h>

namespace gl {

namespace {

bool s_editor_shader_defines = false;

} // namespace

void
set_editor_shader_defines(bool enabled)
{
  s_editor_shader_defines = enabled;
}

structs::string
shader_code::preamble(bool editor_mode)
{
  (void)editor_mode;
  return structs::string("#version 300 es\n"
                         "#define ENV_GLES 1\n"
                         "precision highp float;\n"
                         "precision highp int;\n"
                         "precision highp sampler2D;\n"
                         "precision highp sampler2DArray;\n"
                         "precision highp sampler2DShadow;\n"
                         "precision highp sampler3D;\n");
}

shader_code::shader_code(
  const structs::string& shadname,
  const structs::string& shaderfilename,
  const GLenum shadtype,
  const structs::hashmap<structs::string, structs::string>& compileDefinesMap)
  : name(shadname)
  , m_shader_type(shadtype)
  , m_shader_filename(shaderfilename)
  , m_compile_defines_map(compileDefinesMap)
  , is_for_instanced_rendering(false)
  , id(cNPOS32)
{
  reload(shaderfilename);
}
shader_code::~shader_code()
{
  release();
}

void
shader_code::release()
{
  glDeleteShader(id);
  id = cNPOS32;
}

void
shader_code::reload(const structs::string& shaderfilename)
{
  // m_shader_filename = shaderfilename;
  if (shaderfilename.is_empty()) {
    return;
  }
  platf::file_ifc* shaderFile = platf::openFile(shaderfilename.cstr(), "r");
  load(shaderFile);
  // ASSERT(id != cNPOS32);
  discardFile(shaderFile);
}
void
shader_code::reload()
{
  reload(m_shader_filename);
}

void
shader_code::load(platf::file_ifc* shaderFile)
{
  if (shaderFile == NULL) {
    return;
  }

  m_shader_code = rend::build_shader_compile_source(
    shaderFile->filename().cstr(), m_compile_defines_map, s_editor_shader_defines,
    preamble(s_editor_shader_defines).cstr());
  if (m_shader_code == NULL_STR || m_shader_code.getLength() == 0) {
    return;
  }

  if (id != cNPOS32) {
    release();
  }

  // Do shader code compilation
  ASSERT(id == cNPOS32);
  mLOG(
    platf::log_type::NOTICE, "Compiling %s...", shaderFile->filename().cstr());

  id = glCreateShader(m_shader_type);

  ASSERT(id != cNPOS32);

  const GLchar* code[1];
  code[0] = m_shader_code.cstr();
  GLint len[1];
  len[0] = m_shader_code.getLength();

  glShaderSource(id, 1, code, len);
  glCompileShader(id);

  // check for errors
  bool shaderCompileStatus = shader::check_shader_load_status(
    id, GL_COMPILE_STATUS, false, "Shader compilation failed!");
  if (!shaderCompileStatus) {
    release();
  }
}

structs::string
shader_code::load_source_with_includes(const structs::string& shaderFilePath)
{
  return rend::load_shader_source_with_includes(shaderFilePath.cstr());
}

} // namespace gl