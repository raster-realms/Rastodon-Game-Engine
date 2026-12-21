#ifndef ENGINE_GL_SHADERCODE_H_
#define ENGINE_GL_SHADERCODE_H_

#include <GL/glew.h>

#include "engine/ext.h"
#include "engine/math.h"
#include "engine/platf.h"

namespace gl {

void set_editor_shader_defines(bool enabled);

class shader_code
{
public:
  shader_code(const structs::string& shadname,
             const structs::string& shaderfilename,
             const GLenum shadtype,
             const structs::hashmap<structs::string, structs::string>&
               compileDefinesMap);
  virtual ~shader_code();

  structs::string name;
  structs::string m_shader_code;
  structs::string m_shader_filename;

  structs::hashmap<structs::string, structs::string> m_compile_defines_map;

  GLuint id;
  GLenum m_shader_type;

  bool is_for_instanced_rendering;

  void reload(const structs::string& shaderfilename);
  void reload();

  static structs::string load_source_with_includes(
    const structs::string& shaderFilePath);

private:
  void load(platf::file_ifc* shaderFile);
  void release();
};

}
#endif