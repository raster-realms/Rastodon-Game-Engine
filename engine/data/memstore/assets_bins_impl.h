#include "./assets.h"
#include "./assets_reload_stale_impl.h"

namespace data {

static void
bind_bin_mesh_entry(::scene::visual::mesh* mesh,
                    data::bin* bin,
                    const _size meshIdx)
{
  if (mesh == NULL || bin == NULL) {
    return;
  }
  mesh->binref = bin;
  mesh->storeref = bin->store;
  static_cast<data::memstore_resource*>(mesh)->id = meshIdx;
}

bool load_bins(data::json::object& assetsObj, const asset_load_args& largs) {
  LARGS_VALID(largs);

  if (assetsObj["bins"].type() == data::json::value::TYPE_NIL) {
    return true;
  }

  const structs::string parentFileName= largs.parent_filename;

  data::asset_file_node* loadBinAssetFileNode= NULL;

  data::json::array& binsArr = assetsObj["bins"].unwrap<data::json::array>();
  structs::hashmap<structs::string, bool> presentBins(32);
  for (int bi = 0; bi < binsArr.size(); bi++) {
    data::json::object& binobj = binsArr[bi].unwrap<data::json::object>();

    // parse id
    structs::string& binname = binobj["id"].unwrap<structs::string>();
    presentBins.set(binname, true);

    structs::string binFileName= NULL_STR;

    // parse mode
    bool append_bin_data = false;
    if (binobj["mode"].type() != data::json::value::TYPE_NIL) {
      structs::string& opmode = binobj["mode"].unwrap<structs::string>();
      if (opmode == "append") {
        append_bin_data = true;
      } else if (opmode == "replace") {
        append_bin_data = false;
      }
    }

    data::bin** binref_ = largs.store->bins[binname];
    const bool binExisted = binref_ != NULL;

    if (binExisted && append_bin_data) {
      data::bin* existing = *binref_;
      existing->is_stale = false;
      existing->source_assets_file = parentFileName;
      if (binobj["file"].type() != data::json::value::TYPE_NIL) {
        existing->source_bin_file = binobj["file"].unwrap<structs::string>();
      }
      load_bin_meshes(binobj, existing, largs);
      finalize_bin_merge(existing);
      continue;
    }

    if (binExisted && !append_bin_data) {
      data::bin* binref = *binref_;
      binref->is_stale = false;
      binref->source_assets_file = parentFileName;
      if (binobj["file"].type() != data::json::value::TYPE_NIL) {
        binref->source_bin_file = binobj["file"].unwrap<structs::string>();
        const structs::string binfilename =
          resolve_asset_full_filename(binref->source_bin_file, largs);
        data::bin* loaded = new data::bin();
        loaded->id = binname;
        loaded->store = largs.store;
        if (!load_bin_from_disk(binfilename, loaded) ||
            !merge_bin_from_loaded(binref, loaded)) {
          mSAFE_DELETE(loaded);
          return false;
        }
        mSAFE_DELETE(loaded);
      }
      load_bin_meshes(binobj, binref, largs);
      finalize_bin_merge(binref);
      continue;
    }

    data::bin* binref = new data::bin();
    binref->source_assets_file = parentFileName;
    binref->is_stale = false;

    if (!largs.store->add_bin(binname, binref)) {
      mSAFE_DELETE(binref);
      return false;
    }

    if (binobj["file"].type() != data::json::value::TYPE_NIL) {
      ASSERT(!append_bin_data);
      binref->source_bin_file = binobj["file"].unwrap<structs::string>();
      const structs::string binfilename =
        resolve_asset_full_filename(binref->source_bin_file, largs);
      if (!load_bin_from_disk(binfilename, binref)) {
        largs.store->delete_bin(binname);
        return false;
      }
    }

    if (binobj["file"].type() != data::json::value::TYPE_NIL) {
      binFileName = binref->source_bin_file;
    }
    if (binFileName != NULL_STR && !largs.is_reload) {
      loadBinAssetFileNode = largs.store->add_asset_file_to_load_tree(
        binFileName, data::asset_file_type::ASSETFILE_BIN, parentFileName);
    }

    load_bin_meshes(binobj, binref, largs);
  }
  if (loadBinAssetFileNode != NULL) {
    loadBinAssetFileNode->is_loaded_successfully = true;
  }

  if (largs.is_reload) {
    mark_absent_bins_stale(largs.store->bins, presentBins, parentFileName);
  }

  return true;
}

void load_bin_meshes(data::json::object& binobj, data::bin* binref,
                     const asset_load_args& largs) {
  LARGS_VALID(largs);
  if (binobj["meshes"].type() == data::json::value::TYPE_OBJECT) {
    data::json::object& meshes_dict_ =
        binobj["meshes"].unwrap<data::json::object>();
    // use construct json helper
    auto& keys_ = meshes_dict_.map().keys();
    structs::hashmap<structs::string, bool> present(32);
    for (int i = 0; i < keys_.size(); i++) {
      structs::string& key_ = keys_[i];
      present.set(key_, true);
      structs::string type__;
      data::json::array arr__;
      data::json::parse_constr(meshes_dict_[key_].unwrap<data::json::object>(),
                               type__, arr__);

      ::scene::visual::mesh* newmesh = NULL;

      // generators
      if (type__.equals_i("box_mesh"))  // box
      {
        math::vec3 bisize__ = cVEC_ONE;
        structs::string matname__ = arr__[0].unwrap<structs::string>();
        data::json::parse<math::vec3>(&arr__[1], &bisize__);  // maybe assert
        bool inverse__ = arr__[2].unwrap<bool>();

        // optional (u, v, width, height) sub rect of the material texture
        math::vec4 uvrect__ = math::vec4(0.0f, 0.0f, 1.0f, 1.0f);
        if (arr__.size() > 3) {
          data::json::parse<math::vec4>(&arr__[3], &uvrect__);
        }

        ::scene::visual::material** mat__ = largs.store->materials_map[matname__];
        if (mat__ == NULL) {
          continue;
        }
        newmesh = new ::scene::visual::box_mesh(key_, bisize__, *mat__, inverse__,
                                             uvrect__);
      } else if (type__.equals_i("plane_mesh"))  // plane
      {
        structs::string matname__ = arr__[0].unwrap<structs::string>();
        double edgelen__ = arr__[1].unwrap<double>();
        ::scene::visual::material** mat__ = largs.store->materials_map[matname__];
        if (mat__ == NULL) {
          continue;
        }
        newmesh = new ::scene::visual::plane_mesh(key_, edgelen__, *mat__);
      } else if (type__.equals_i("uv_sphere_mesh"))  // uv_sphere
      {
        structs::string matname__ = arr__[0].unwrap<structs::string>();
        double radius__ = arr__[1].unwrap<double>();
        uint8 segmH = (uint8)arr__[2].unwrap<double>();
        uint8 segmV = (uint8)arr__[3].unwrap<double>();

        ::scene::visual::material** mat__ = largs.store->materials_map[matname__];
        if (mat__ == NULL) {
          continue;
        }
        newmesh = new ::scene::visual::uv_sphere_mesh(key_, *mat__, segmH, segmV,
                                                    radius__);
      }
      if (newmesh != nullptr) {
        ::scene::visual::mesh** existing = binref->meshes[key_];
        if (existing != NULL && *existing != NULL) {
          (*existing)->reload_geometry_from(*newmesh);
          mSAFE_DELETE(newmesh);
        } else {
          binref->meshes.set(key_, newmesh);
        }
        const _size meshIdx = binref->meshes.find_index(key_);
        ::scene::visual::mesh* meshSlot = binref->meshes.values()[meshIdx];
        if (meshSlot != NULL) {
          bind_bin_mesh_entry(meshSlot, binref, meshIdx);
          static_cast<data::memstore_resource*>(meshSlot)->is_stale = false;
        }
      }
    }
  }
}

}  // namespace data