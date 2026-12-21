#include "./assets.h"
#include "../m3d/m3d_loader.h"

namespace data {
namespace {

static const char* ASSET_MESH_BIN_ID = "mesh";

static data::bin*
ensure_asset_mesh_bin(data::memstore* store)
{
  if (store == NULL) {
    return NULL;
  }
  data::bin* binRef = store->bin(ASSET_MESH_BIN_ID);
  if (binRef != NULL) {
    return binRef;
  }
  binRef = new data::bin();
  binRef->id = ASSET_MESH_BIN_ID;
  binRef->store = store;
  if (!store->add_bin(ASSET_MESH_BIN_ID, binRef)) {
    mSAFE_DELETE(binRef);
    return NULL;
  }
  return binRef;
}

static void
release_m3d_load_result(data::m3d_loader::load_result& loaded)
{
  for (int ai = 0; ai < loaded.animations.size(); ++ai) {
    mSAFE_DELETE(loaded.animations[ai]);
  }
  loaded.animations.clear_size();
  loaded.metadata.clear();
  loaded.mesh = NULL;
  loaded.armature = NULL;
  loaded.ok = false;
  loaded.action_count = 0;
}

static bool
is_mesh_unchanged(data::memstore* store,
                  const structs::string& meshName,
                  const structs::string& fileName,
                  int64 mtime,
                  bool fixUpAxis)
{
  const data::m3d_loader::mesh_metadata* meta =
    store->find_mesh_m3d_metadata(meshName);
  return meta != NULL && store->mesh_in_bin(ASSET_MESH_BIN_ID, meshName) != NULL &&
         meta->source_file == fileName && meta->source_mtime == mtime &&
         meta->fix_up_axis == fixUpAxis;
}

static ::scene::visual::material*
find_mesh_part_material(data::memstore* store, const structs::string& name)
{
  if (name.is_empty()) {
    return NULL;
  }
  ::scene::visual::material** slot = store->materials_map[name];
  return slot != NULL && *slot != NULL && !(*slot)->is_stale ? *slot : NULL;
}

} // namespace

bool
load_meshes(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["meshes"].type() == data::json::value::TYPE_NIL) {
    return true;
  }

  if (ensure_asset_mesh_bin(largs.store) == NULL) {
    return false;
  }

  data::json::array& meshesArr =
    assetsObj["meshes"].unwrap<data::json::array>();
  structs::hashmap<structs::string, bool> present(32);
  for (int i = 0; i < meshesArr.size(); ++i) {
    data::json::object& meshobj = meshesArr[i].unwrap<data::json::object>();

    structs::string& meshname = meshobj["name"].unwrap<structs::string>();
    present.set(meshname, true);

    structs::string& meshfile = meshobj["file"].unwrap<structs::string>();
    const structs::string meshFileName = resolve_asset_full_filename(meshfile, largs);
    if (meshFileName.is_empty()) {
      return false;
    }

    data::m3d_loader::load_options options;
    if (meshobj["fix_up_axis"].type() == data::json::value::TYPE_BOOLEAN) {
      options.fix_up_axis = meshobj["fix_up_axis"].unwrap<bool>();
    } else if (meshobj["fix_up_axis"].type() == data::json::value::TYPE_NUMBER) {
      options.fix_up_axis = meshobj["fix_up_axis"].unwrap<double>() > 0.0;
    }

    int64 mtime = 0;
    platf::file_modification_time(meshFileName.cstr(), &mtime);
    if (largs.is_reload &&
        is_mesh_unchanged(
          largs.store, meshname, meshFileName, mtime, options.fix_up_axis)) {
      continue;
    }

    data::m3d_loader::load_result loaded =
      data::m3d_loader::load_file(meshFileName.cstr(), 0, options);
    if (!loaded.ok || loaded.mesh == NULL) {
      data::m3d_loader::free_result(loaded);
      return false;
    }

    loaded.mesh->name = meshname;
    if (!largs.store->register_bin_mesh(ASSET_MESH_BIN_ID, meshname, loaded.mesh)) {
      data::m3d_loader::free_result(loaded);
      return false;
    }

    loaded.metadata.source_file = meshFileName;
    loaded.metadata.source_mtime = mtime;
    loaded.metadata.fix_up_axis = options.fix_up_axis;
    largs.store->adopt_mesh_m3d_metadata(meshname, loaded.metadata);

    loaded.mesh = NULL;
    loaded.armature = NULL;
    release_m3d_load_result(loaded);
  }

  if (largs.is_reload) {
    data::bin* binRef = largs.store->bin(ASSET_MESH_BIN_ID);
    if (binRef != NULL) {
      for (int mi = (int)binRef->meshes.size() - 1; mi >= 0; --mi) {
        const structs::string& key = binRef->meshes.keys()[mi];
        if (!present[key]) {
          largs.store->clear_mesh_m3d_metadata(key);
          binRef->meshes.remove(key);
        }
      }
    }
  }

  return true;
}

// Gives each part of a mesh its material, when the materials are there. The mesh
// says which ones in "materials", a name for each part in the order of its file.
// A part that is not in that list uses the material with the name it has in the
// file of the mesh.
bool
bind_mesh_materials(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["meshes"].type() != data::json::value::TYPE_ARRAY) {
    return true;
  }
  data::json::array& meshesArr =
    assetsObj["meshes"].unwrap<data::json::array>();
  for (int i = 0; i < meshesArr.size(); ++i) {
    data::json::object& meshobj = meshesArr[i].unwrap<data::json::object>();
    const structs::string& meshname = meshobj["name"].unwrap<structs::string>();
    ::scene::visual::mesh* mesh =
      largs.store->mesh_in_bin(ASSET_MESH_BIN_ID, meshname);
    const data::m3d_loader::mesh_metadata* meta =
      largs.store->find_mesh_m3d_metadata(meshname);
    if (mesh == NULL || meta == NULL) {
      continue;
    }

    data::json::array* names =
      meshobj["materials"].type() == data::json::value::TYPE_ARRAY
        ? &meshobj["materials"].unwrap<data::json::array>()
        : NULL;
    ::scene::visual::material_refs_list& parts = mesh->meshdata.default_mat_refs;
    for (int pi = 0; pi < (int)parts.size(); ++pi) {
      ::scene::visual::material* mat = NULL;
      if (names != NULL && pi < (int)names->size() &&
          (*names)[pi].type() == data::json::value::TYPE_STRING) {
        mat = find_mesh_part_material(largs.store,
                                      (*names)[pi].unwrap<structs::string>());
      }
      if (mat == NULL && pi < (int)meta->materials.size()) {
        mat = find_mesh_part_material(largs.store, meta->materials[pi].name);
      }
      if (mat == NULL) {
        mat = find_mesh_part_material(largs.store, "__default_m3d");
      }
      if (mat != NULL) {
        parts[pi] = mat->get_reference();
      }
    }
  }
  return true;
}

} // namespace data
