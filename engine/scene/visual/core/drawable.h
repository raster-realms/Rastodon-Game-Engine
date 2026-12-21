#ifndef ENGINE_SCENE_VISUAL_DRAWABLE_H_
#define ENGINE_SCENE_VISUAL_DRAWABLE_H_

#include "../../../dll.h"
#include "../../../ext.h"
#include "../../../gl.h"
#include "../../../platf.h"
#include "./drawable_instance.h"
#include "./drawlist.h"
#include "./material.h"

namespace data {
class memstore;
}

namespace scene {
namespace visual {

// #define TM_MAX_INST 256

enum class drawable_type
{
  DRAWTYPE_GENERIC,
  DRAWTYPE_MESH,
  DRAWTYPE_SKINNED_MESH
};

class drawable
{

  friend class drawable_instance;
  friend class drawlist;

public:
  // counts each change of its vertices (what its bounds were worked out of)
  _size m_shape_changes = 0;

  static ENGINE_DATA _size id_counter;

  enum state
  {
    STATE_NULL = 0,
    STATE_READY = 1,
    STATE_BOUND = 2
  };

  drawable();
  virtual ~drawable();

  virtual void init();
  virtual void bind();
  virtual void unbind();
  virtual void uninit();

  virtual void render(uint32 matindex);
  virtual void render_instanced(uint32 matindex, _size num_instances);

  // info
  inline bool is_bound() const { return m_state == drawable::STATE_BOUND; }

  // const structs::string name;
  const _size id; // for identifying the drawable
  _size m_num_attributes;

  // material ids
  // virtual const structs::list<data::material_ref>& material_refs() const = 0;

  virtual const material_refs_list& default_material_refs() const = 0;

  // void add_material_ref(const ::scene::visual::material* mat);
  // void add_material_ref(const data::resource_ref& gmatref);
  //_size get_locamat_id(const data::resource_ref& gmatref) const;
  // inline void clear_material_refs() { m_mat_ids.clear(); }

  virtual drawable_type get_drawable_type() const;

protected:
  state m_state;
  _size priority;
  // which instances' buffer its vertex layout reads (drawlist), 0: none yet
  _size m_instance_layout = 0;
  // structs::list<material_binding> m_mat_ids;
};

} // namespace visual
} // namespace scene
#endif
