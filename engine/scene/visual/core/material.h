#ifndef ENGINE_SCENE_VISUAL_MATERIAL_H_
#define ENGINE_SCENE_VISUAL_MATERIAL_H_

#include "../../../gl.h"
#include "../../../math.h"
#include "../../../platf.h"

#include "../../../data/memstore/memstore_resource.h"
namespace scene {
namespace visual {

class material : public data::memstore_resource
{
public:
  friend class drawlist;

  material(const structs::string& name, gl::shader* shad = NULL);
  virtual ~material();

  // shader
  inline void set_shader(gl::shader* shad)
  {
    m_shader = shad;
    vars.set_shader(shad);
  }
  inline gl::shader* get_shader() const { return m_shader; }

  inline bool is_for_instanced_rendering(bool skinned = false)
  {
    if (m_shader == NULL) {
      return false;
    }
    return m_shader->is_for_instanced_rendering(skinned);
  }

  gl::uniform_data vars;

  bool is_translucent;
  bool shadow_bind_textures;
  float priority; // higher priority = drawn later

  virtual void bind();

protected:
  // shader
  gl::shader* m_shader;
};

typedef structs::list<data::material_ref> material_refs_list;

}
}
#endif