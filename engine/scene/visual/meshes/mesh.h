#ifndef ENGINE_SCENE_VISUAL_MESH_H_
#define ENGINE_SCENE_VISUAL_MESH_H_

#include "../../../ext.h"
#include "../../../geom.h"
#include "../../armature/armature_ctl.h"

// #include "../../armature/armature_ctl_node.h"

#include "../../../data/memstore/memstore_resource.h"
#include <engine/rend/types.h>
#include "../../../memory/pointers.h"
#include "../core/drawable.h"
#include "../core/drawable_instance.h"
#include "./meshdata.h"

// #define MESH_DRAWLIST_BUCKETS 32
#define MESH_MAX_ATTRIBUTES 32

namespace scene {
namespace visual {

class mesh
  : public ::scene::visual::drawable
  , public data::memstore_resource
{
protected:
  enum attr_index
  {
    POSITION_VB,
    TEXCOORD_VB,
    NORMAL_VB,
    TANGENT_VB,
    JOINT_INDICES_VB,
    JOINT_WEIGHTS_VB,
  };
  enum attr_count
  {
    NUM_BUFFERS = 5 // 4 + 1 for indices
    ,
    NUM_BUFFERS_ARMAT = 7 // 6 + 1 for indices
  };

public:
  static const int MAX_ATTRIBUTES = MESH_MAX_ATTRIBUTES;
  // static const int MAX_DRAWLIST_BUCKETS= MESH_DRAWLIST_BUCKETS;

  mesh(const structs::string& meshname);
  mesh(const mesh& orig);
  virtual ~mesh();

  virtual void set_armature_ctl(::scene::armature_ctl* ctl);
  inline ::scene::armature_ctl* get_armature_ctl() { return m_armature_ctl; }

  virtual void init();
  virtual void reinit();
  // meshdata's places, normals and tangents have changed, as many as before:
  // only they are sent again
  void vertices_changed();

  void reload_geometry_from(const ::scene::visual::mesh& src);

  virtual void bind();
  virtual void unbind();
  virtual void uninit();

  virtual void render(uint32 matindex);
  virtual void render_instanced(uint32 matindex, _size num_instances);

  virtual drawable_type get_drawable_type() const;

  // baked collider
  inline void bake_set_collider(geom::collider* collider)
  {
    if (bake_collider != NULL) {
      delete bake_collider;
    }
    bake_collider = collider;
    if (bake_collider != NULL) {
      bake_collider->is_active = true;
    }
  }
  // Its own triangles as the collider (see geom::mesh_collider).
  void use_mesh_collider();
  inline geom::collider* bake_get_collider() { return bake_collider; }

  // the bounding sphere of meshdata.positions, in the mesh's own space
  // (worked out on first use); false for a mesh with no positions
  bool local_bounds(math::vec3& outCenter, float& outRadius);
  // the corners of the box around them
  bool local_box(math::vec3& outMin, math::vec3& outMax);

  // For a mesh that is only drawn: once it is on the card its meshdata is let go
  // (all but the materials). It cannot be picked, copied or changed after that,
  // nor initialized a second time.
  void forget_data();
  // inline ::scene::armature_ctl* get_armature_ctl() const { return m_armature; }

  // mesh data
  ::scene::visual::mesh_data meshdata;

  const material_refs_list& default_material_refs() const override;

protected:
  void reload_bake_collider_from(const ::scene::visual::mesh& src);

  geom::collider* bake_collider; // owned

  bool m_bounds_valid = false;
  math::vec3 m_bounds_min, m_bounds_max;

  bool m_forget_data = false;
  void let_go_of_data();

  rend::BufferHandle m_vertex_buffer_objects[MESH_MAX_ATTRIBUTES];
  rend::VertexLayoutHandle m_vertex_array_object;

  structs::list<structs::pair<_size, _size>> m_material_index_offsets;

  // armature
  ::scene::armature_ctl* m_armature_ctl;
};

} // namespace visual
} // namespace scene
#endif
