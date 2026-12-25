#include <platforms/gles/common/shaders/uniformdata.h>

#include <platforms/gles/common/texture.h>
#include <platforms/gles/common/shaders/shader.h>
#include <platforms/gles/common/shaders/shaderprogram.h>

#define mDEFINE_UNIFORM_FUNC(type, ctype, uniformtype)                         \
  void uniform_data::set_##type(const structs::string& key, ctype& val)        \
  {                                                                            \
    uniforms_##type.set(                                                       \
      key.cstr(),                                                              \
      structs::pair<ctype, _size>(val,                                         \
                                  (m_shader != NULL)                           \
                                    ? m_shader->get_uniform_locat(key.cstr())  \
                                    : cNPOS));                                 \
  }                                                                            \
  void uniform_data::update_locat_##type(const structs::string& key)           \
  {                                                                            \
    ASSERT(m_shader != NULL);                                                  \
    uniforms_##type[key.cstr()]->second =                                      \
      m_shader->get_uniform_locat(key.cstr());                                 \
  }                                                                            \
  void uniform_data::unset_##type(const structs::string& key)                  \
  {                                                                            \
    uniforms_##type.remove(key.cstr());                                        \
  }

#define mBIND_UNIFORMS(type, ctype, uniformtype)                               \
  for (int si = 0; si < uniforms_##type.size(); si++) {                        \
                                                                               \
    auto keyval__ = uniforms_##type.keyval(si);                                \
    structs::pair<ctype, _size>& pair_ = keyval__.second;                      \
    ctype val_ = pair_.first;                                                  \
    gl::shader::uniform##uniformtype(                                          \
      pair_.second != cNPOS                                                    \
        ? pair_.second                                                         \
        : m_shader->get_uniform_locat(keyval__.first.cstr()),                  \
      val_);                                                                   \
  }

namespace gl {

uniform_data::uniform_data()
  : m_shader(NULL)
  , m_locat_prog(NULL)
{
}

uniform_data::~uniform_data() {}

void
uniform_data::clear_uniform_values()
{
  uniforms_texmap.clear();
  uniforms_float.clear();
  uniforms_vec3.clear();
  uniforms_vec4.clear();
  uniforms_mat4.clear();
  m_locat_prog = NULL;
}

#define mREFRESH_UNIFORM_LOCATS(type)                                          \
  for (int i = 0; i < uniforms_##type.size(); ++i) {                           \
    auto& pair_ = uniforms_##type.values()[i];                                 \
    pair_.second = m_shader->get_uniform_locat(uniforms_##type.keys()[i].cstr()); \
  }

void
uniform_data::refresh_uniform_locats()
{
  if (m_shader == NULL) {
    m_locat_prog = NULL;
    return;
  }

  gl::shader_program* prog = m_shader->active_program();
  if (prog == NULL) {
    m_locat_prog = NULL;
    return;
  }

  mREFRESH_UNIFORM_LOCATS(texmap);
  mREFRESH_UNIFORM_LOCATS(float);
  mREFRESH_UNIFORM_LOCATS(vec3);
  mREFRESH_UNIFORM_LOCATS(vec4);
  mREFRESH_UNIFORM_LOCATS(mat4);

  m_locat_prog = prog;
}

#undef mREFRESH_UNIFORM_LOCATS

void
uniform_data::bind_uniforms()
{
  if (m_shader != NULL) {
    gl::shader_program* prog = m_shader->active_program();
    if (prog != m_locat_prog) {
      refresh_uniform_locats();
    }
  }

  // bind textures
  // const structs::list<structs::keyval<structs::pair<texture_binding, _size>
  // >*>& texmaps_= uniforms_texmap.data();
  for (int di = 0; di < uniforms_texmap.size(); di++) {
    auto keyval__ = uniforms_texmap.keyval(di);

    _size locat_ = keyval__.second.second;
    texture_binding& texbind_ = keyval__.second.first;

    gl::texture* val_ = texbind_.first.get_texture();
    ASSERT(val_ != NULL);
    val_->bind(texbind_.second);
    if (locat_ != cNPOS) {
      m_shader->texsampler(locat_, texbind_.second);
    } else {
      m_shader->texsampler(m_shader->get_uniform_locat(keyval__.first.cstr()),
                           texbind_.second);
    }
  }

  // bind float properties
  mBIND_UNIFORMS(float, float, 1f);

  // bind vec3 properties
  mBIND_UNIFORMS(vec3, math::vec3, 3f);

  // bind vec4 properties
  mBIND_UNIFORMS(vec4, math::vec4, 4f);

  // bind vec4 properties
  mBIND_UNIFORMS(mat4, math::mat4, 16f);
}

// floats
mDEFINE_UNIFORM_FUNC(float, float, uniform1f);
// vec3s
mDEFINE_UNIFORM_FUNC(vec3, math::vec3, uniform3f);
// vec4s
mDEFINE_UNIFORM_FUNC(vec4, math::vec4, uniform4f);
// mat4s
mDEFINE_UNIFORM_FUNC(mat4, math::mat4, uniform16f);
// tex maps
mDEFINE_UNIFORM_FUNC(texmap, texture_binding, texsampler);
}

#undef mBIND_UNIFORMS
#undef mDEFINE_UNIFORM_FUNC