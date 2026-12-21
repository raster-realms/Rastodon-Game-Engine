#ifndef ENGINE_DATA_MEMSTORE_H_
#define ENGINE_DATA_MEMSTORE_H_

#include "../../dll.h"
#include <engine/rend/gl_constants.h>
#include "../../gl.h"
#include "../../platf.h"
#include "../../scene.h"
#include "../../ui.h"

#include "../bin/bin.h"
#include "../m3d/m3d_loader.h"
#include "./memstore_usage_impl.h"

namespace data {

class memstore
{
public:
  static ENGINE_DATA memstore global;

  memstore();
  virtual ~memstore();
  void clear();

  // queries

  // TODO: Should deprecate!
  template<typename T>
  static T* get_resource(const structs::string& resurl);

  void append_res_urls_to_list(data::res_type resType,
                               structs::list<structs::string>& idslist,
                               bool addTypePrefix = true);

  static data::resource_ref get_resource_ref(const structs::string& resurl);

  data::resource_ref get_resource_ref(const structs::string& resCollName,
                                      const structs::string& resName,
                                      data::res_type resType);

  const structs::string get_resource_name(data::res_type resType,
                                          _size resId) const;

  data::bin* bin(const structs::string& binId);
  data::mesh_ref mesh_ref_in_bin(const structs::string& binId,
                                 const structs::string& meshName);
  ::scene::visual::mesh* mesh_in_bin(const structs::string& binId,
                                   const structs::string& meshName);
  ::scene::animation* animation_in_bin(const structs::string& binId,
                                     const structs::string& animName);
  ::scene::armature_ctl* controller_in_bin(const structs::string& binId,
                                         const structs::string& ctlName);

  _size bin_mesh_count(const structs::string& binId);
  const structs::string& bin_mesh_name_at(const structs::string& binId,
                                          _size index);
  ::scene::visual::mesh* mesh_in_bin_at(const structs::string& binId, _size index);
  const structs::list<structs::string>& bin_mesh_names(
    const structs::string& binId);

  _size bin_animation_count(const structs::string& binId);
  const structs::string& bin_animation_name_at(const structs::string& binId,
                                               _size index);
  ::scene::animation* animation_in_bin_at(const structs::string& binId,
                                        _size index);

  _size bin_controller_count(const structs::string& binId);
  const structs::string& bin_controller_name_at(const structs::string& binId,
                                                _size index);
  ::scene::armature_ctl* controller_in_bin_at(const structs::string& binId,
                                            _size index);

  bool add_bin(const structs::string& id, data::bin* bin);
  void replace_bin(const structs::string& id, data::bin* bin);
  bool delete_bin(const structs::string& id);
  bool reload_bin(const structs::string& binId);

  bool load_texture(
    const structs::string& key,
    const structs::string& filename,
    structs::string* textureFileSource,
    const gl::texture::tex_params tparams = gl::texture::tex_params(),
    const uint32 nframes = 1,
    const uint32 ncols = 0,
    const structs::string* assetRelativePath = NULL);
  bool load_embedded_texture(
    const structs::string& key,
    const structs::string& embeddedPath,
    structs::string* textureFileSource,
    const gl::texture::tex_params tparams = gl::texture::tex_params(),
    const structs::string* assetRelativePath = NULL);
  void adopt_mesh_m3d_metadata(const structs::string& meshName,
                               m3d_loader::mesh_metadata& metadata);
  void clear_mesh_m3d_metadata(const structs::string& meshName);
  const m3d_loader::mesh_metadata* find_mesh_m3d_metadata(
    const structs::string& meshName) const;
  bool add_texture(const structs::string& key, gl::texture* texture);
  bool release_runtime_texture(const structs::string& key);
  bool reload_texture(const structs::string& key);
  bool reload_asset_file(const structs::string& assetFileName);
  bool reload_asset_file_if_changed(const structs::string& assetFileName);
  int reload_all_asset_files();
  int reload_dirty_asset_files();
  void refresh_live_consumers_after_reload();
  bool register_bin_mesh(const structs::string& binId,
                         const structs::string& meshName,
                         ::scene::visual::mesh* mesh);
  bool load_texture_font(const structs::string& key,
                         const structs::string& filename);

  void add_material(::scene::visual::material* material);
  bool remove_material(const structs::string& name); // (it is not deleted)

  // shaders
  bool load_shader_code(
    const structs::string& key,
    const structs::string& shadercodefname,
    const uint32 codetype,
    bool forInstancedRendering,
    const structs::hashmap<structs::string, structs::string>&
      compileDefinesMap);
  bool load_shader_program(const structs::string& key,
                           gl::shader_code* vertcode,
                           gl::shader_code* fragcode);
  bool load_shader(const structs::string& key,
                   gl::shader_program* renderprog,
                   gl::shader_program* shadowprog = NULL,
                   gl::shader_program* skinned_renderprog = NULL,
                   gl::shader_program* skinned_shadowprog = NULL);

  // bins
  structs::hashmap<structs::string, data::bin*> bins;
  structs::hashmap<structs::string, m3d_loader::mesh_metadata*>
    m3d_mesh_metadata;

  // materials
  // structs::list<::scene::visual::material*> materials;
  // a removed one leaves its place empty (NULL) for the next new one: the
  // others stay where they are, as the meshes name them by their place
  structs::hashmap<structs::string, ::scene::visual::material*> materials_map;
  structs::list<_size> free_materials;

  // textures. A released one leaves its place empty (NULL, under a key of its
  // own) for the next new one: the others stay where they are, as the
  // materials name them by their place
  structs::hashmap<structs::string, asset<gl::texture>*> textures;
  structs::list<_size> free_textures;
  asset<gl::texture>* new_texture_asset(const structs::string& key);

  // texture fonts
  structs::hashmap<structs::string, stored_resource<gl::texture_font>*>
    texture_fonts;

  // shaders
  structs::hashmap<structs::string, stored_resource<gl::shader_code>*>
    shader_codes;
  structs::hashmap<structs::string, stored_resource<gl::shader_program>*>
    shader_programs;
  structs::hashmap<structs::string, stored_resource<gl::shader>*> shaders;

  // ui
  structs::hashmap<structs::string, stored_resource<::ui::screen>*> screens;

  // Asset tree
  asset_file_node* asset_tree_root;

  // Function to add an asset to the file load  tree
  asset_file_node* add_asset_file_to_load_tree(
    const structs::string& asset_name,
    asset_file_type fileType,
    const structs::string& parent_name = "");

  // Helper function to find a node in the asset tree
  asset_file_node* find_asset_file_node(asset_file_node* from,
                                        const structs::string& name);

  void update_resource_usage();

  void note_resource_bind(data::res_type type,
                          _size resid,
                          _size binIndex = cNPOS);
  bool query_resource_used(data::res_type type,
                           _size resid,
                           _size binIndex = cNPOS) const;
  void note_shader_bind(gl::shader* shader);

  _size bin_index(data::bin* bin) const;

  template<typename T>
  stored_resource<T>* emplace_stored(
    structs::hashmap<structs::string, stored_resource<T>*>& map,
    const structs::string& key,
    T* value,
    data::res_type type);

  void bind_texture_asset(const structs::string& key,
                          data::asset<gl::texture>* texAsset);

private:
  structs::string resolve_texture_disk_path(data::asset<gl::texture>* resRef);

  memstore_usage_state m_usage;
};

template<typename T>
stored_resource<T>*
memstore::emplace_stored(
  structs::hashmap<structs::string, stored_resource<T>*>& map,
  const structs::string& key,
  T* value,
  data::res_type type)
{
  stored_resource<T>* entry = new stored_resource<T>(key, value, type, this);
  map.set(key, entry);
  const _size idx = map.find_index(key);
  entry->bind_to_memstore(this, idx);
  return entry;
}

}
#endif
