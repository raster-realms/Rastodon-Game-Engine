#ifndef ENGINE_GL_UNIFORMCTX_H_
#define ENGINE_GL_UNIFORMCTX_H_

#include "engine/math.h"
#include "engine/platf.h"

#include "../texture.h"

#include "engine/data/memstore/memstore_resource.h"

#define mDECLARE_UNIFORM_FUNC(type, ctype)                                     \
  void set_##type(const structs::string& key, ctype& val);                     \
  void update_locat_##type(const structs::string& key);                        \
  void unset_##type(const structs::string& key);

namespace gl {

typedef structs::pair<data::texture_ref, _size>
  texture_binding; // texture resource ref, binding unit

class shader;
class shader_program;

class uniform_data
{
public:
  uniform_data();
  ~uniform_data();

  virtual void bind_uniforms();

  void clear_uniform_values();
  void refresh_uniform_locats();

  inline gl::shader* get_shader() { return m_shader; }

  inline void set_shader(gl::shader* shad, bool clearCachedIndices = true)
  {
    m_shader = shad;

#define CLEAR_CACHED_UNIFORM_INDICES(maplist)                                  \
  for (int i = 0; i < maplist.size(); ++i) {                                   \
    maplist.values()[i].second = cNPOS;                                        \
  }

    if (clearCachedIndices) {
      CLEAR_CACHED_UNIFORM_INDICES(uniforms_texmap)
      CLEAR_CACHED_UNIFORM_INDICES(uniforms_float)
      CLEAR_CACHED_UNIFORM_INDICES(uniforms_vec3)
      CLEAR_CACHED_UNIFORM_INDICES(uniforms_vec4)
      CLEAR_CACHED_UNIFORM_INDICES(uniforms_mat4)
    }

#undef CLEAR_CACHED_UNIFORM_INDICES
    m_locat_prog = NULL;
  }

  // texmap uniforms
  mDECLARE_UNIFORM_FUNC(texmap, texture_binding);
  // float uniforms
  mDECLARE_UNIFORM_FUNC(float, float);
  // vec3 uniforms
  mDECLARE_UNIFORM_FUNC(vec3, math::vec3);
  // vec4 uniforms
  mDECLARE_UNIFORM_FUNC(vec4, math::vec4);
  // mat4 uniforms
  mDECLARE_UNIFORM_FUNC(mat4, math::mat4);

  // protected:
  structs::hashmap<structs::string, structs::pair<texture_binding, _size>>
    uniforms_texmap;
  structs::hashmap<structs::string, structs::pair<float, _size>> uniforms_float;
  structs::hashmap<structs::string, structs::pair<math::vec3, _size>>
    uniforms_vec3;
  structs::hashmap<structs::string, structs::pair<math::vec4, _size>>
    uniforms_vec4;
  structs::hashmap<structs::string, structs::pair<math::mat4, _size>>
    uniforms_mat4;

protected:
  gl::shader* m_shader;
  gl::shader_program* m_locat_prog;
};
}
#undef mDECLARE_UNIFORM_FUNC

#endif