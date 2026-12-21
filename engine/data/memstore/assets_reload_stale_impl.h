#ifndef ENGINE_DATA_MEMSTORE_ASSETS_RELOAD_STALE_IMPL_H_
#define ENGINE_DATA_MEMSTORE_ASSETS_RELOAD_STALE_IMPL_H_

#include "../bin/bin.h"
#include "platforms/gles/common/texture.h"
#include "platforms/gles/common/texturefont.h"
#include "platforms/gles/common/shaders/shader.h"
#include "platforms/gles/common/shaders/shadercode.h"
#include "platforms/gles/common/shaders/shaderprogram.h"
#include "../../ui/ui.h"
#include "../../scene/animations/animation.h"
#include "./memstore.h"
#include "./memstore_resource.h"
#include "../../scene/armature/armature_ctl.h"
#include "../../scene/visual/meshes/mesh.h"
#include "./memstore_resource.h"

namespace data {

template<typename T>
struct resource_stale_traits;

template<>
struct resource_stale_traits<::scene::visual::mesh>
{
  static bool is_stale(::scene::visual::mesh* p)
  {
    return p != NULL &&
           static_cast<data::memstore_resource*>(p)->is_stale;
  }
  static void set_stale(::scene::visual::mesh* p, bool stale)
  {
    if (p != NULL) {
      static_cast<data::memstore_resource*>(p)->is_stale = stale;
    }
  }
};

template<>
struct resource_stale_traits<::scene::animation>
{
  static bool is_stale(::scene::animation* p) { return p != NULL && p->is_stale; }
  static void set_stale(::scene::animation* p, bool stale)
  {
    if (p != NULL) {
      p->is_stale = stale;
    }
  }
};

template<>
struct resource_stale_traits<::scene::armature_ctl>
{
  static bool is_stale(::scene::armature_ctl* p)
  {
    return p != NULL && p->is_stale;
  }
  static void set_stale(::scene::armature_ctl* p, bool stale)
  {
    if (p != NULL) {
      p->is_stale = stale;
    }
  }
};

template<>
struct resource_stale_traits<::scene::visual::material>
{
  static bool is_stale(::scene::visual::material* p)
  {
    return p != NULL &&
           static_cast<data::memstore_resource*>(p)->is_stale;
  }
  static void set_stale(::scene::visual::material* p, bool stale)
  {
    if (p != NULL) {
      static_cast<data::memstore_resource*>(p)->is_stale = stale;
    }
  }
};

template<>
struct resource_stale_traits<data::asset<gl::texture>>
{
  static bool is_stale(data::asset<gl::texture>* p)
  {
    return p != NULL &&
           static_cast<data::memstore_resource*>(p)->is_stale;
  }
  static void set_stale(data::asset<gl::texture>* p, bool stale)
  {
    if (p != NULL) {
      static_cast<data::memstore_resource*>(p)->is_stale = stale;
    }
  }
};

inline bool
should_mark_resource_stale(memstore_resource* res,
                           const structs::string& reloadedAssetsFile)
{
  if (res == NULL || reloadedAssetsFile.is_empty()) {
    return false;
  }
  if (!res->owning_assets_file.is_empty() &&
      res->owning_assets_file != reloadedAssetsFile) {
    return false;
  }
  return true;
}

template<typename T>
inline bool
mark_absent_entry_stale(T* entry, const structs::string& reloadedAssetsFile)
{
  return true;
}

template<>
inline bool
mark_absent_entry_stale<::scene::visual::mesh>(::scene::visual::mesh* entry,
                                             const structs::string& file)
{
  return should_mark_resource_stale(
    static_cast<memstore_resource*>(entry), file);
}

template<>
inline bool
mark_absent_entry_stale<::scene::visual::material>(::scene::visual::material* entry,
                                                 const structs::string& file)
{
  return should_mark_resource_stale(
    static_cast<memstore_resource*>(entry), file);
}

template<>
inline bool
mark_absent_entry_stale<data::asset<gl::texture>>(
  data::asset<gl::texture>* entry,
  const structs::string& file)
{
  if (entry == NULL || file.is_empty()) {
    return false;
  }
  if (!entry->asset_file_source().is_empty() &&
      entry->asset_file_source() != file) {
    return false;
  }
  return true;
}

template<typename T>
void
mark_absent_resources_stale(
  structs::hashmap<structs::string, T*>& dest,
  const structs::hashmap<structs::string, bool>& stillPresent,
  const structs::string& reloadedAssetsFile = NULL_STR)
{
  for (_size di = 0; di < dest.size(); ++di) {
    const structs::string& key = dest.keys()[di];
    if (stillPresent[key] != NULL) {
      continue;
    }
    T* entry = dest.values()[di];
    if (entry == NULL) {
      continue;
    }
    if (!mark_absent_entry_stale(entry, reloadedAssetsFile)) {
      continue;
    }
    resource_stale_traits<T>::set_stale(entry, true);
  }
}

template<typename T>
void
mark_absent_stored_resources_stale(
  structs::hashmap<structs::string, stored_resource<T>*>& dest,
  const structs::hashmap<structs::string, bool>& stillPresent,
  const structs::string& reloadedAssetsFile = NULL_STR)
{
  for (_size di = 0; di < dest.size(); ++di) {
    const structs::string& key = dest.keys()[di];
    if (stillPresent[key] != NULL) {
      continue;
    }
    stored_resource<T>* entry = dest.values()[di];
    if (entry == NULL) {
      continue;
    }
    if (!should_mark_resource_stale(entry, reloadedAssetsFile)) {
      continue;
    }
    entry->is_stale = true;
  }
}

inline void
mark_absent_bins_stale(
  structs::hashmap<structs::string, data::bin*>& dest,
  const structs::hashmap<structs::string, bool>& stillPresent,
  const structs::string& reloadedAssetsFile = NULL_STR)
{
  for (_size di = 0; di < dest.size(); ++di) {
    const structs::string& key = dest.keys()[di];
    if (stillPresent[key] != NULL) {
      continue;
    }
    data::bin* entry = dest.values()[di];
    if (entry == NULL) {
      continue;
    }
    if (!reloadedAssetsFile.is_empty() &&
        entry->source_assets_file != reloadedAssetsFile) {
      continue;
    }
    entry->is_stale = true;
  }
}

inline bool
resource_belongs_to_assets_file(const structs::string& owner,
                                const structs::string& assetsFile)
{
  return !assetsFile.is_empty() && owner == assetsFile;
}

inline void
mark_bin_maps_stale(data::bin* bin)
{
  if (bin == NULL) {
    return;
  }
  bin->is_stale = true;
  for (_size mi = 0; mi < bin->meshes.size(); ++mi) {
    ::scene::visual::mesh* mesh = bin->meshes.values()[mi];
    if (mesh != NULL) {
      resource_stale_traits<::scene::visual::mesh>::set_stale(mesh, true);
    }
  }
  for (_size ai = 0; ai < bin->animations.size(); ++ai) {
    ::scene::animation* anim = bin->animations.values()[ai];
    if (anim != NULL) {
      anim->is_stale = true;
    }
  }
  for (_size ci = 0; ci < bin->controllers.size(); ++ci) {
    ::scene::armature_ctl* ctl = bin->controllers.values()[ci];
    if (ctl != NULL) {
      ctl->is_stale = true;
    }
  }
}

inline void
mark_memstore_resources_stale_for_asset_file(data::memstore* store,
                                             const structs::string& assetsFile)
{
  if (store == NULL || assetsFile.is_empty()) {
    return;
  }

  for (_size mi = 0; mi < store->materials_map.size(); ++mi) {
    ::scene::visual::material* mat = store->materials_map.values()[mi];
    if (mat != NULL &&
        resource_belongs_to_assets_file(mat->owning_assets_file, assetsFile)) {
      mat->is_stale = true;
    }
  }

  for (_size ti = 0; ti < store->textures.size(); ++ti) {
    asset<gl::texture>* tex = store->textures.values()[ti];
    if (tex != NULL &&
        (resource_belongs_to_assets_file(tex->owning_assets_file, assetsFile) ||
         resource_belongs_to_assets_file(tex->asset_file_source(), assetsFile))) {
      tex->is_stale = true;
    }
  }

  for (_size bi = 0; bi < store->bins.size(); ++bi) {
    data::bin* bin = store->bins.values()[bi];
    if (bin != NULL && bin->source_assets_file == assetsFile) {
      mark_bin_maps_stale(bin);
    }
  }

  for (_size i = 0; i < store->shader_codes.size(); ++i) {
    stored_resource<gl::shader_code>* entry = store->shader_codes.values()[i];
    if (entry != NULL &&
        resource_belongs_to_assets_file(entry->owning_assets_file, assetsFile)) {
      entry->is_stale = true;
    }
  }
  for (_size i = 0; i < store->shader_programs.size(); ++i) {
    stored_resource<gl::shader_program>* entry = store->shader_programs.values()[i];
    if (entry != NULL &&
        resource_belongs_to_assets_file(entry->owning_assets_file, assetsFile)) {
      entry->is_stale = true;
    }
  }
  for (_size i = 0; i < store->shaders.size(); ++i) {
    stored_resource<gl::shader>* entry = store->shaders.values()[i];
    if (entry != NULL &&
        resource_belongs_to_assets_file(entry->owning_assets_file, assetsFile)) {
      entry->is_stale = true;
    }
  }
  for (_size i = 0; i < store->texture_fonts.size(); ++i) {
    stored_resource<gl::texture_font>* entry = store->texture_fonts.values()[i];
    if (entry != NULL &&
        resource_belongs_to_assets_file(entry->owning_assets_file, assetsFile)) {
      entry->is_stale = true;
    }
  }
  for (_size i = 0; i < store->screens.size(); ++i) {
    stored_resource<::ui::screen>* entry = store->screens.values()[i];
    if (entry != NULL &&
        resource_belongs_to_assets_file(entry->owning_assets_file, assetsFile)) {
      entry->is_stale = true;
    }
  }
}

} // namespace data

#endif
