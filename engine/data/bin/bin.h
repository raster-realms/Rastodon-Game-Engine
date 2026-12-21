#ifndef ENGINE_DATA_COLLADA_H_
#define ENGINE_DATA_COLLADA_H_

#include "../../dll.h"
#include "../../platf.h"
#include "../../res.h"
#include "../../scene.h"

namespace data {

class memstore;

class bin
{
public:
  // values are in sync with the COLLADA2BIN tool def
  enum node_type
  {
    NODE_TYPE_SCENEOBJ = 0,
    NODE_TYPE_ARMATURE_JOINT = 1,
    NODE_TYPE_ARMATURE_CTL = 2
  };
  // values are in sync with the COLLADA2BIN tool def
  enum instance_type
  {
    SCENEOBJ_NONE = -1,
    SCENEOBJ_MESH = 1,
    SCENEOBJ_SKINNED_MESH = 2,
    SCENEOBJ_LIGHT = 3
  };

  static ENGINE_DATA ::scene::scene* repo_scene;

  static bool load(res::stream* binDoc, data::bin* bin);

  static data::game_object* construct_scene_object(
    ::scene::scene* scene,
    data::bin* binobj,
    const int nodeType,
    const structs::string& name,
    const structs::string& id,
    const int instanceType,
    const structs::string& instanceTargetId);

  bin();
  virtual ~bin();

  structs::string id;
  ::scene::scene* scene;
  data::memstore* store;
  structs::string source_bin_file;
  bool is_stale = false;
  structs::string source_assets_file;

  // Load/merge only — gameplay and editor use memstore::mesh_in_bin, mesh_in_bin_at, etc.
  structs::hashmap<structs::string, ::scene::visual::mesh*> meshes;
  structs::hashmap<structs::string, ::scene::animation*> animations;
  structs::hashmap<structs::string, ::scene::armature_ctl*> controllers;

  // materials lookup
  struct bin_material_data
  {
    inline bin_material_data(const structs::string& matName = NULL_STR,
                             _size binStoreMatId = cNPOS)
      : mat_name(matName)
      , store_mat_id(binStoreMatId)
    {}
    structs::string mat_name;
    _size store_mat_id;
  };
  structs::list<bin_material_data>
    binToMemstoreMatLookup; // an ordered list of the global material ids of
                            // the local materials

  void clear();
};

} // namespace data

#endif