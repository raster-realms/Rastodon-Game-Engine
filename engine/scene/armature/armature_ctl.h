#ifndef ENGINE_SCENE_ARMATURECTL_H_
#define ENGINE_SCENE_ARMATURECTL_H_

#include "../../ext.h"
#include "../../math.h"
#include "../../platf.h"
#include "../animations/animation.h"

namespace data {
class memstore;
}

namespace scene {

namespace visual {
class mesh;
}

// TODO: Make this into a resource.
class armature_ctl {
 public:
  class armature_joint {
   public:
    armature_joint();
    ~armature_joint();

    structs::string name;
    structs::string id;
    uint32 index;

    // hierarchy
    uint32 parent_joint_index;
    structs::list<uint32> child_joint_indices;

    math::mat4 local_transform;     // parant-bone space transform
    math::mat4 inv_bind_transform;  // object-space transform

    ::scene::armature_ctl* ctl;
    ::scene::animation* animation;
  };

  bool is_stale = false;

 public:
  armature_ctl();
  virtual ~armature_ctl();

  structs::string name;
  structs::string id;
  structs::string skin_mesh_name;

  ::scene::visual::mesh* skin_mesh_ref; // set by bin merge; do not cache elsewhere

  math::mat4 local_transform;
  math::mat4 bind_shape_matrix;

  structs::list<::scene::armature_ctl::armature_joint> joints;
  structs::hashmap<structs::string, uint32> joints_map;
  uint32 root_joint_index;

  structs::list<math::vec3> skin_vertex_assoc;
  structs::list<math::vec3> skin_vertex_weights;

  mCLONEABLE(::scene::armature_ctl);

  uint32 find_joint_index_by_id(const structs::string& id) const;
  void finalize_skeleton();

  void reload_from(const ::scene::armature_ctl& src);

  void report_usage();
  bool is_used() const;

  data::memstore* usage_store = NULL;
  _size usage_bin_index = cNPOS;
  _size usage_index = cNPOS;
};

}  // namespace scene

#endif