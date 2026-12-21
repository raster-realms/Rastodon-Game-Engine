#ifndef ENGINE_DATA_MEMSTORE_ASSET_FILES_IMPL_H_
#define ENGINE_DATA_MEMSTORE_ASSET_FILES_IMPL_H_

#include "./assets.h"
#include "./assets_reload_stale_impl.h"
#include "./memstore.h"

namespace data {

inline void
mark_asset_file_tree_resources_stale(data::memstore* store,
                                     data::asset_file_node* node)
{
  if (store == NULL || node == NULL) {
    return;
  }
  mark_memstore_resources_stale_for_asset_file(store, node->name);
  for (_size ci = 0; ci < node->children.size(); ++ci) {
    mark_asset_file_tree_resources_stale(store, node->children[ci]);
  }
}

inline void
mark_pack_removed_includes_stale(
  data::memstore* store,
  data::asset_file_node* packNode,
  const structs::hashmap<structs::string, bool>& stillIncluded)
{
  if (store == NULL || packNode == NULL) {
    return;
  }
  for (_size ci = 0; ci < packNode->children.size(); ++ci) {
    data::asset_file_node* child = packNode->children[ci];
    if (child == NULL) {
      continue;
    }
    if (stillIncluded[child->name] != NULL) {
      continue;
    }
    mark_asset_file_tree_resources_stale(store, child);
  }
}

inline structs::string
asset_file_disk_path(const asset_file_node* node)
{
  if (node == NULL || node->name.is_empty()) {
    return NULL_STR;
  }
  structs::list<structs::string> data_dirs = node->load_data_dirs;
  if (data_dirs.is_empty()) {
    asset_load_args defaults;
    data_dirs = defaults.data_dirs;
  }
  return try_resolve_asset_full_filename(node->name, data_dirs);
}

inline void
sync_asset_file_mtime(asset_file_node* node)
{
  if (node == NULL) {
    return;
  }
  const structs::string path = asset_file_disk_path(node);
  if (path.is_empty()) {
    return;
  }
  int64 mtime = 0;
  if (platf::file_modification_time(path.cstr(), &mtime)) {
    node->source_mtime_seconds = mtime;
  }
}

inline bool
asset_file_is_dirty(const asset_file_node* node)
{
  if (node == NULL) {
    return false;
  }
  if (node->source_mtime_seconds == 0) {
    return true;
  }
  const structs::string path = asset_file_disk_path(node);
  if (path.is_empty()) {
    return true;
  }
  int64 mtime = 0;
  if (!platf::file_modification_time(path.cstr(), &mtime)) {
    return true;
  }
  return mtime != node->source_mtime_seconds;
}

inline void
sync_asset_file_subtree_mtimes(asset_file_node* node)
{
  if (node == NULL) {
    return;
  }
  sync_asset_file_mtime(node);
  for (_size ci = 0; ci < node->children.size(); ++ci) {
    sync_asset_file_subtree_mtimes(node->children[ci]);
  }
}

inline bool
reload_dirty_asset_file_subtree(memstore* store, asset_file_node* node)
{
  if (node == NULL || store == NULL) {
    return false;
  }

  const bool self_dirty = asset_file_is_dirty(node);
  if (self_dirty) {
    return store->reload_asset_file(node->name);
  }

  bool any = false;
  for (_size ci = 0; ci < node->children.size(); ++ci) {
    if (reload_dirty_asset_file_subtree(store, node->children[ci])) {
      any = true;
    }
  }
  return any;
}

}

#endif
