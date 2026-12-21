#ifndef ENGINE_GL_SHADERPROGRAM_H_
#define ENGINE_GL_SHADERPROGRAM_H_

#include "engine/platf.h"
#include "./shadercode.h"
#include <GL/glew.h>
#include <engine/rend/pipeline.h>
#include <engine/rend/shader_metadata.h>

#include "engine/memory.h"

namespace gl {

class shader;

enum shader_uniform_loc
{
  UL_PROJECTION = 0,
  UL_VIEW = 1,
  UL_VIEWPORT = 2,
  UL_CAMPOS = 3,
  UL_T = 4,
  UL_DT = 5,
  UL_MATERIAL_VAR_BASE = 6,
  UL_DRAW_TR_POS = 32,
  UL_DRAW_TR_ROT = 33,
  UL_DRAW_TR_SCL = 34,
  UL_DRAW_CLIP = 35,
  UL_DRAW_PARAMS = 36,
  UL_DRAW_EDITOR_PARAMS = 37,
  UL_JOINT_TRANSFORMS = 38,
  UL_JOINT_TRANSFORMS_ALT = 39,
  UL_UI_TEX = 40,
  UL_UI_DRAW_MODE = 41,
  UL_UI_COL_FORE = 42,
  UL_UI_COL_BACK = 43,
  UL_UI_COL_STROKE = 44,
  UL_UI_BOUNDS = 45,
  UL_UNIFORM_LOC_CACHE_SIZE = 64
};

class shader_program : public rend::pipeline_ifc
                    , public rend::uniform_binder_ifc
{
private:
  friend class shader;

public:
  enum program_type
  {
    PROGRAM_RENDERPASS = 0,
    PROGRAM_SHADOWPASS = 1,
    PROGRAM_TYPES_COUNT = 2
  };

  shader_program(const structs::string& progname,
                gl::shader_code* vertcode,
                gl::shader_code* fragcode);
  ~shader_program();

  void reload(bool reloadShaderCodes = false);
  bool reload() override;

  GLuint get_uniform_locat(const char* varname);
  GLuint cached_uniform_loc(int slot, const char* varname);
  void clear_uniform_loc_cache();

  rend::PipelineHandle handle() const override { return id; }
  void bind() override;
  rend::uniform_binder_ifc* uniforms() override { return this; }
  void bind_render_uniforms(const math::mat4& projection,
                            const math::mat4& view,
                            const math::vec3& campos,
                            const math::vec4& viewport) override;
  void bind_clock() override;

  _size uniform_location(const char* name) override;
  void uniform1i(_size location, int value) override;
  void uniform1f(_size location, float value) override;
  void uniform2f(_size location, float x, float y) override;
  void uniform3f(_size location, const math::vec3& vec) override;
  void uniform4f(_size location, const math::vec4& vec) override;
  void uniform9f(_size location, const math::mat3& mat, bool transposed) override;
  void uniform16f(_size location, const math::mat4& mat, bool transposed) override;
  void bind_texture(_size location, rend::texture_ifc* texture, int unit) override;
  void bind_texture(_size location, rend::TextureHandle texture, int unit) override;

  structs::string name;

  GLuint get_program_attr_index(const structs::string& attrName)
  {
    GLuint* attr = m_attrs[attrName];
    if (attr == NULL) {
      return m_attrs.set(attrName, glGetAttribLocation(id, attrName.cstr()));
    }
    return *attr;
  }

  // a whole-number pair (ivec2)
  void uniform2i(_size location, int x, int y);

  inline const gl::shader_code* fragment_code() const { return m_fragcode; }

  void use();
  // no program in use after this
  static void unuse();
  void bind_render_uniforms(const math::mat4* mat4_projection,
                            const math::mat4* mat4_view,
                            const math::vec2* vec2_viewport,
                            const math::vec3* vec3_campos);
  void bind_uniforms_floatN(
    const structs::hashmap<structs::string, structs::triple<float*, int, int>>&
      uniformDataToBind);

private:
  void release();

  structs::hashmap<structs::string, GLuint> m_attrs;

  GLint m_uniform_loc_cache[UL_UNIFORM_LOC_CACHE_SIZE];

  GLuint id;
  gl::shader_code* m_vertcode;
  gl::shader_code* m_fragcode;

  rend::shader_metadata m_metadata;
};

}

#endif
