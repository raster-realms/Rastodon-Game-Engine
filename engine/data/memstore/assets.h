#ifndef ENGINE_DATA_ASSETS_H_
#define ENGINE_DATA_ASSETS_H_

#include "../../platf.h"
#include "../../ui.h"
#include "../json/jsmnpp.h"
#include "../load_steps.h"
#include "./memstore.h"

namespace data {

class asset_load_args
{
public:
  asset_load_args();
  asset_load_args(const asset_load_args& oth);
  structs::list<structs::string> data_dirs;
  data::memstore* store= NULL;
  structs::string parent_filename= NULL_STR;
  bool is_reload = false;
};

structs::string try_resolve_asset_full_filename(
  const structs::string& assetFilename,
  const structs::list<structs::string>& data_dirs);
structs::string resolve_asset_full_filename(const structs::string& assetFilename, const asset_load_args& largs = asset_load_args());

asset_load_args load_extra_include_dirs(data::json::object& assetsObj,
               const asset_load_args& largs = asset_load_args());

bool
load_assets_file(const structs::string& assetsFilename,
                 const asset_load_args& largs = asset_load_args(),
                 bool isReload = false);

// `openFiles` are the files that lead to this one, none of them can be
// preloaded by it.
bool
load_assets_object(data::json::object& assetsObj,
                   const structs::string& assetFileName,
                   const structs::list<structs::string>& openFiles,
                   const asset_load_args& largs = asset_load_args(),
                   bool isReload = false);

// The same two, to be done step by step. `assetsObj` has to outlive its task.
load_task*
new_load_assets_file_task(const structs::string& assetsFilename,
                          const structs::list<structs::string>& openFiles,
                          const asset_load_args& largs = asset_load_args(),
                          bool isReload = false);
load_task*
new_load_assets_task(data::json::object& assetsObj,
                     const structs::string& assetFileName,
                     const structs::list<structs::string>& openFiles,
                     const asset_load_args& largs = asset_load_args(),
                     bool isReload = false);

// TEXTURES
bool
load_textures(data::json::object& assetsObj,
              const asset_load_args& largs = asset_load_args());
bool
load_fonts(data::json::object& assetsObj,
           const asset_load_args& largs = asset_load_args());

// MATERIALS
bool
load_materials(data::json::object& assetsObj,
               const asset_load_args& largs = asset_load_args());

// SHADERS
bool
load_shadercodes(data::json::object& assetsObj,
                 const asset_load_args& largs = asset_load_args());
bool
load_shaderprogs(data::json::object& assetsObj,
                 const asset_load_args& largs = asset_load_args());
bool
load_shaders(data::json::object& assetsObj,
             const asset_load_args& largs = asset_load_args());

// BINS
bool
load_bins(data::json::object& assetsObj,
          const asset_load_args& largs = asset_load_args());

bool
load_meshes(data::json::object& assetsObj,
            const asset_load_args& largs = asset_load_args());

bool
bind_mesh_materials(data::json::object& assetsObj,
                    const asset_load_args& largs = asset_load_args());

bool
load_bin_from_disk(const structs::string& diskPath, data::bin* bin);

bool
merge_bin_from_loaded(data::bin* target, data::bin* loaded);
void finalize_bin_merge(data::bin* target);

bool
reapply_bin_json_config(const structs::string& binId,
                        data::json::object& assetsObj,
                        data::bin* bin,
                        const asset_load_args& largs);

bool
reapply_bin_json_config_from_assets_file(const structs::string& binId,
                                         data::bin* bin,
                                         const asset_load_args& largs);

void
load_bin_meshes(data::json::object& binobj,
                data::bin* binref,
                const asset_load_args& largs);

// ui
bool
load_ui_screens(data::json::object& assetsObj,
                const asset_load_args& largs = asset_load_args());
bool
constr_pos(data::json::object& posObj, ::ui::pos& pos);
bool
constr_size(data::json::object& sizeObj, ::ui::size& size);

}
#endif