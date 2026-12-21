#include "../../ext.h"
#include <engine/rend/gl_constants.h>
#include "../../res.h"

#include <string.h>

#include "../bin/helpers.h"
#include "./assets.h"
#include "./memstore.h"
#include "./memstore_asset_files_impl.h"
#include "./memstore_live_reload_impl.h"

namespace data {

memstore memstore::global = memstore();

memstore::memstore()
  : bins(structs::hashmap<structs::string, data::bin*>(32))
  , m3d_mesh_metadata(
      structs::hashmap<structs::string, m3d_loader::mesh_metadata*>(32))
  , textures(
      structs::hashmap<structs::string, asset<gl::texture>*>(32))
  , texture_fonts(
      structs::hashmap<structs::string, stored_resource<gl::texture_font>*>(4))
  , shader_codes(
      structs::hashmap<structs::string, stored_resource<gl::shader_code>*>(4))
  , shader_programs(
      structs::hashmap<structs::string, stored_resource<gl::shader_program>*>(4))
  , shaders(
      structs::hashmap<structs::string, stored_resource<gl::shader>*>(4))
  , screens(
      structs::hashmap<structs::string, stored_resource<::ui::screen>*>(4))
  , asset_tree_root(new asset_file_node("root"))
{
}

memstore::~memstore()
{
  clear();
  mSAFE_DELETE(asset_tree_root);
}

template<typename T>
void
clear_maplist(structs::hashmap<structs::string, T>& maplist)
{
  for (_size vi = 0; vi < maplist.size(); vi++) {
    auto keyval__ = maplist.keyval(vi);
    mSAFE_DELETE(keyval__.second);
  }
  maplist.clear();
}

void
memstore::clear()
{
  m_usage.clear();
  clear_maplist<data::bin*>(bins); // destroy bins
  clear_maplist<m3d_loader::mesh_metadata*>(m3d_mesh_metadata);
  clear_maplist<asset<gl::texture>*>(textures);
  free_textures.clear();
  clear_maplist<stored_resource<gl::texture_font>*>(texture_fonts);
  clear_maplist<stored_resource<gl::shader>*>(shaders);
  clear_maplist<stored_resource<gl::shader_program>*>(shader_programs);
  clear_maplist<stored_resource<gl::shader_code>*>(shader_codes);
  clear_maplist<stored_resource<::ui::screen>*>(screens);

  clear_maplist(materials_map); // destroy materials
  free_materials.clear();
}

data::bin*
memstore::bin(const structs::string& binId)
{
  data::bin** slot = bins[binId];
  return slot != NULL ? *slot : NULL;
}

data::mesh_ref
memstore::mesh_ref_in_bin(const structs::string& binId,
                          const structs::string& meshName)
{
  return data::mesh_ref(
    get_resource_ref(binId, meshName, res_type::RESTYPE_MESHES));
}

::scene::visual::mesh*
memstore::mesh_in_bin(const structs::string& binId,
                      const structs::string& meshName)
{
  return mesh_ref_in_bin(binId, meshName).as_mesh();
}

_size
memstore::bin_mesh_count(const structs::string& binId)
{
  data::bin* b = bin(binId);
  return b != NULL ? b->meshes.size() : 0;
}

const structs::string&
memstore::bin_mesh_name_at(const structs::string& binId, _size index)
{
  static structs::string empty;
  data::bin* b = bin(binId);
  if (b == NULL || index >= b->meshes.size()) {
    return empty;
  }
  return b->meshes.keys()[index];
}

::scene::visual::mesh*
memstore::mesh_in_bin_at(const structs::string& binId, _size index)
{
  data::bin* b = bin(binId);
  if (b == NULL || index >= b->meshes.size()) {
    return NULL;
  }
  return b->meshes.values()[index];
}

const structs::list<structs::string>&
memstore::bin_mesh_names(const structs::string& binId)
{
  static structs::list<structs::string> empty;
  data::bin* b = bin(binId);
  return b != NULL ? b->meshes.keys() : empty;
}

_size
memstore::bin_animation_count(const structs::string& binId)
{
  data::bin* b = bin(binId);
  return b != NULL ? b->animations.size() : 0;
}

const structs::string&
memstore::bin_animation_name_at(const structs::string& binId, _size index)
{
  static structs::string empty;
  data::bin* b = bin(binId);
  if (b == NULL || index >= b->animations.size()) {
    return empty;
  }
  return b->animations.keys()[index];
}

::scene::animation*
memstore::animation_in_bin_at(const structs::string& binId, _size index)
{
  data::bin* b = bin(binId);
  if (b == NULL || index >= b->animations.size()) {
    return NULL;
  }
  return b->animations.values()[index];
}

_size
memstore::bin_controller_count(const structs::string& binId)
{
  data::bin* b = bin(binId);
  return b != NULL ? b->controllers.size() : 0;
}

const structs::string&
memstore::bin_controller_name_at(const structs::string& binId, _size index)
{
  static structs::string empty;
  data::bin* b = bin(binId);
  if (b == NULL || index >= b->controllers.size()) {
    return empty;
  }
  return b->controllers.keys()[index];
}

::scene::armature_ctl*
memstore::controller_in_bin_at(const structs::string& binId, _size index)
{
  data::bin* b = bin(binId);
  if (b == NULL || index >= b->controllers.size()) {
    return NULL;
  }
  return b->controllers.values()[index];
}

::scene::animation*
memstore::animation_in_bin(const structs::string& binId,
                           const structs::string& animName)
{
  return get_resource_ref(binId, animName, res_type::RESTYPE_ANIMATIONS)
    .as_animation();
}

::scene::armature_ctl*
memstore::controller_in_bin(const structs::string& binId,
                            const structs::string& ctlName)
{
  return get_resource_ref(binId, ctlName, res_type::RESTYPE_CONTROLLERS)
    .as_controller();
}

bool
memstore::add_bin(const structs::string& id, data::bin* bin)
{
  ASSERT(id.getLength() != 0);
  if (id.getLength() == 0) {
    return false;
  }
  ASSERT(bin != NULL);
  if (bin == NULL) {
    return false;
  }
  if (bins[id] != NULL)
    return false;
  bins.set(id, bin);
  bin->id = id;
  bin->store = this;
  return true;
}

void
memstore::replace_bin(const structs::string& id, data::bin* bin)
{
  ASSERT(bin != NULL);
  const _size idx = bins.find_index(id);
  if (idx == cNPOS) {
    add_bin(id, bin);
    return;
  }
  mSAFE_DELETE(bins.values()[idx]);
  bins.values()[idx] = bin;
  bin->id = id;
  bin->store = this;
}

bool
memstore::delete_bin(const structs::string& id)
{
  data::bin** bin_ = bins[id];
  if (bin_ != NULL) {
    mSAFE_DELETE(*bin_);
    bins.remove(id);
    return true;
  }
  return false;
}

bool
memstore::reload_bin(const structs::string& binId)
{
  if (binId.getLength() == 0) {
    return false;
  }
  data::bin* prev = bin(binId);
  if (prev == NULL) {
    mLOG(platf::log_type::WARNING, "Bin \"%s\" not found.", binId.cstr());
    return false;
  }

  asset_load_args largs;
  largs.store = this;
  largs.is_reload = true;
  largs.parent_filename = prev->source_assets_file;
  asset_file_node* assetsNode =
    prev->source_assets_file.is_empty()
      ? NULL
      : find_asset_file_node(asset_tree_root, prev->source_assets_file);
  if (assetsNode != NULL && !assetsNode->load_data_dirs.is_empty()) {
    largs.data_dirs = assetsNode->load_data_dirs;
  } else {
    asset_load_args defaults;
    largs.data_dirs = defaults.data_dirs;
  }

  data::bin* loaded = new data::bin();
  loaded->id = binId;
  loaded->store = this;

  if (!prev->source_bin_file.is_empty()) {
    const structs::string binfilename =
      resolve_asset_full_filename(prev->source_bin_file, largs);
    if (!load_bin_from_disk(binfilename, loaded)) {
      mSAFE_DELETE(loaded);
      return false;
    }
  }

  if (!merge_bin_from_loaded(prev, loaded)) {
    mSAFE_DELETE(loaded);
    return false;
  }
  mSAFE_DELETE(loaded);

  if (!reapply_bin_json_config_from_assets_file(binId, prev, largs)) {
    return false;
  }
  refresh_live_consumers_after_reload();
  mLOG(platf::log_type::SUCCESS, "Reloaded bin \"%s\".", binId.cstr());
  return true;
}

structs::string
memstore::resolve_texture_disk_path(data::asset<gl::texture>* resRef)
{
  if (!resRef->m_disk_path.is_empty()) {
    return resRef->m_disk_path;
  }
  if (resRef->m_asset_relative_path.is_empty() ||
      resRef->m_asset_file_source.is_empty()) {
    return NULL_STR;
  }

  asset_load_args largs;
  largs.store = this;
  data::asset_file_node* node = find_asset_file_node(asset_tree_root,
                                                     resRef->m_asset_file_source);
  if (node != NULL && !node->load_data_dirs.is_empty()) {
    largs.data_dirs = node->load_data_dirs;
  } else {
    asset_load_args defaults;
    largs.data_dirs = defaults.data_dirs;
  }
  largs.parent_filename = resRef->m_asset_file_source;
  return resolve_asset_full_filename(resRef->m_asset_relative_path, largs);
}

static bool
parse_embedded_texture_path(const structs::string& path,
                            structs::string& meshName,
                            int& textureIndex)
{
  const char* cpath = path.cstr();
  if (cpath == NULL || strncmp(cpath, "embedded:", 9) != 0) {
    return false;
  }
  const char* body = cpath + 9;
  if (body[0] == '\0') {
    return false;
  }
  const char* slash = strrchr(body, '/');
  if (slash == NULL || slash == body || slash[1] == '\0') {
    return false;
  }
  meshName = structs::string(body, 0, (uint32)(slash - body));
  textureIndex = atoi(slash + 1);
  return meshName.getLength() > 0 && textureIndex >= 0;
}

static const m3d_loader::texture_desc*
find_m3d_texture_desc(const m3d_loader::mesh_metadata* meta, int textureIndex)
{
  if (meta == NULL || textureIndex < 0) {
    return NULL;
  }
  for (int ti = 0; ti < meta->textures.size(); ++ti) {
    const m3d_loader::texture_desc& desc = meta->textures[ti];
    if (desc.index == textureIndex) {
      return &desc;
    }
  }
  if (textureIndex < meta->textures.size()) {
    return &meta->textures[textureIndex];
  }
  return NULL;
}

static gl::texture*
texture_from_m3d_pixels(const char* name,
                        const m3d_loader::texture_desc& desc,
                        const gl::texture::tex_params& tparams)
{
  if (name == NULL || desc.pixels == NULL || desc.width <= 0 ||
      desc.height <= 0 || desc.channels < 1 || desc.channels > 4) {
    return NULL;
  }

  int32 format = rend::consts::RGBA;
  int32 internalFormat = rend::consts::RGBA8;
  switch (desc.channels) {
    case 1:
      format = rend::consts::RED;
      internalFormat = rend::consts::R8;
      break;
    case 2:
      format = rend::consts::RG;
      internalFormat = rend::consts::RG8;
      break;
    case 3:
      format = rend::consts::RGB;
      internalFormat = rend::consts::RGB8;
      break;
    case 4:
    default:
      format = rend::consts::RGBA;
      internalFormat = rend::consts::RGBA8;
      break;
  }

  return new gl::texture(name,
                         (uint32)desc.width,
                         (uint32)desc.height,
                         format,
                         internalFormat,
                         rend::consts::UNSIGNED_BYTE,
                         tparams,
                         (uint8*)desc.pixels,
                         0);
}

void
memstore::clear_mesh_m3d_metadata(const structs::string& meshName)
{
  if (meshName.is_empty()) {
    return;
  }
  const _size idx = m3d_mesh_metadata.find_index(meshName);
  if (idx == cNPOS) {
    return;
  }
  mSAFE_DELETE(m3d_mesh_metadata.values()[idx]);
  m3d_mesh_metadata.remove(meshName);
}

void
memstore::adopt_mesh_m3d_metadata(const structs::string& meshName,
                                  m3d_loader::mesh_metadata& metadata)
{
  if (meshName.is_empty()) {
    metadata.clear();
    return;
  }

  clear_mesh_m3d_metadata(meshName);

  m3d_loader::mesh_metadata* stored = new m3d_loader::mesh_metadata();
  transfer_mesh_metadata(*stored, metadata);
  static uint32 last_load_id = 0;
  stored->load_id = ++last_load_id;
  m3d_mesh_metadata.set(meshName, stored);
}

const m3d_loader::mesh_metadata*
memstore::find_mesh_m3d_metadata(const structs::string& meshName) const
{
  if (meshName.is_empty()) {
    return NULL;
  }
  const _size idx = m3d_mesh_metadata.find_index(meshName);
  if (idx == cNPOS) {
    return NULL;
  }
  return m3d_mesh_metadata.values()[idx];
}

bool
memstore::load_embedded_texture(
  const structs::string& key,
  const structs::string& embeddedPath,
  structs::string* textureFileSource,
  const gl::texture::tex_params tparams,
  const structs::string* assetRelativePath)
{
  if (key.getLength() == 0 || embeddedPath.is_empty()) {
    return false;
  }

  structs::string meshName;
  int textureIndex = -1;
  if (!parse_embedded_texture_path(embeddedPath, meshName, textureIndex)) {
    mLOG(platf::log_type::ERROR,
         "Invalid embedded texture path: \"%s\".",
         embeddedPath.cstr());
    return false;
  }

  const m3d_loader::mesh_metadata* meta = find_mesh_m3d_metadata(meshName);
  if (meta == NULL) {
    mLOG(platf::log_type::ERROR,
         "Embedded texture \"%s\" references mesh \"%s\" which is not loaded.",
         embeddedPath.cstr(),
         meshName.cstr());
    return false;
  }

  const m3d_loader::texture_desc* desc =
    find_m3d_texture_desc(meta, textureIndex);
  if (desc == NULL || desc->pixels == NULL) {
    mLOG(platf::log_type::ERROR,
         "Embedded texture \"%s\" index %d not found in mesh \"%s\".",
         embeddedPath.cstr(),
         textureIndex,
         meshName.cstr());
    return false;
  }

  _size texIndex = textures.find_index(key);
  data::asset<gl::texture>* resRef = NULL;
  if (texIndex == cNPOS) {
    resRef = new_texture_asset(key);
  } else {
    resRef = textures.values()[texIndex];
  }

  if (textureFileSource != NULL) {
    resRef->m_asset_file_source = *textureFileSource;
    resRef->owning_assets_file = *textureFileSource;
  }
  if (assetRelativePath != NULL) {
    resRef->m_asset_relative_path = *assetRelativePath;
  } else {
    resRef->m_asset_relative_path = embeddedPath;
  }
  resRef->m_disk_path = NULL_STR;
  resRef->m_nframes = 1;
  resRef->m_ncols = 0;
  resRef->m_tex_params = tparams;

  gl::texture* current = resRef->get();
  if (current != NULL && resRef->m_mesh_load_id == meta->load_id &&
      resRef->m_mesh_texture_index == textureIndex) {
    current->apply_params(tparams);
    resRef->is_stale = false;
    return true;
  }

  gl::texture* new_texture = texture_from_m3d_pixels(key.cstr(), *desc, tparams);
  if (new_texture == NULL) {
    mLOG(platf::log_type::ERROR,
         "Failed to upload embedded texture \"%s\".",
         key.cstr());
    return false;
  }

  const bool loaded = resRef->reload(new_texture);
  if (loaded) {
    resRef->is_stale = false;
    resRef->m_mesh_load_id = meta->load_id;
    resRef->m_mesh_texture_index = textureIndex;
    new_texture->set_usage_memstore_asset(resRef);
  }
  return loaded;
}

bool
memstore::load_texture(const structs::string& key,
                       const structs::string& filename,
                       structs::string* textureFileSource,
                       const gl::texture::tex_params tparams,
                       const uint32 nframes,
                       const uint32 ncols,
                       const structs::string* assetRelativePath)
{
  if (key.getLength() == 0 || filename.is_empty() ||
      !platf::fileExists(filename.cstr())) {
    return false;
  }

  _size texIndex = textures.find_index(key);
  data::asset<gl::texture>* resRef = NULL;
  if (texIndex == cNPOS) {
    resRef = new_texture_asset(key);
  } else {
    resRef = textures.values()[texIndex];
  }

  platf::file_ifc* textureFile = platf::openFile(filename.cstr(), "rb");
  if (textureFile == NULL) {
    mLOG(platf::log_type::ERROR,
         "Texture file not found: \"%s\".",
         filename.cstr());
    return false;
  }

  if (textureFileSource != NULL) {
    resRef->m_asset_file_source = *textureFileSource;
    resRef->owning_assets_file = *textureFileSource;
  }
  if (assetRelativePath != NULL) {
    resRef->m_asset_relative_path = *assetRelativePath;
  }
  resRef->m_disk_path = filename;
  resRef->m_nframes = nframes;
  resRef->m_ncols = ncols;
  resRef->m_tex_params = tparams;

  gl::texture* activeTex = resRef->get();
  if (activeTex != NULL && nframes < 2 &&
      activeTex->texture_type() == rend::consts::TEXTURE_2D) {
    activeTex->apply_params(tparams);
    const bool reloaded = activeTex->reload_from_file(textureFile);
    discardFile(textureFile);
    if (reloaded) {
      resRef->is_stale = false;
    }
    return reloaded;
  }

  gl::texture* new_texture = NULL;
  if (nframes < 2) {
    new_texture = new gl::texture(key.cstr(), textureFile, tparams);
  } else {
    new_texture =
      new gl::texture_array(key.cstr(), textureFile, nframes, ncols, tparams);
  }

  discardFile(textureFile);

  if (textureFileSource != NULL) {
    resRef->m_asset_file_source = *textureFileSource;
    resRef->owning_assets_file = *textureFileSource;
  }
  if (assetRelativePath != NULL) {
    resRef->m_asset_relative_path = *assetRelativePath;
  }
  resRef->m_disk_path = filename;
  resRef->m_nframes = nframes;
  resRef->m_ncols = ncols;
  resRef->m_tex_params = tparams;
  const bool loaded = resRef->reload(new_texture);
  if (loaded) {
    resRef->is_stale = false;
    gl::texture* tex = resRef->get();
    if (tex != NULL) {
      tex->set_usage_memstore_asset(resRef);
    }
  }
  return loaded;
}

bool
memstore::reload_texture(const structs::string& key)
{
  if (key.getLength() == 0) {
    return false;
  }
  data::asset<gl::texture>** slot = textures[key];
  if (slot == NULL || *slot == NULL) {
    return false;
  }
  data::asset<gl::texture>* resRef = *slot;

  if (!resRef->m_asset_relative_path.is_empty() &&
      strncmp(resRef->m_asset_relative_path.cstr(), "embedded:", 9) == 0) {
    return load_embedded_texture(key,
                                 resRef->m_asset_relative_path,
                                 resRef->m_asset_file_source.is_empty()
                                   ? NULL
                                   : &resRef->m_asset_file_source,
                                 resRef->m_tex_params,
                                 &resRef->m_asset_relative_path);
  }

  const structs::string filename = resolve_texture_disk_path(resRef);
  if (filename.is_empty()) {
    mLOG(platf::log_type::WARNING,
         "Texture \"%s\" has no reload path. Reload its asset file once, or "
         "restart after loading.",
         key.cstr());
    return false;
  }
  resRef->m_disk_path = filename;

  platf::file_ifc* textureFile = platf::openFile(filename.cstr(), "rb");
  if (textureFile == NULL) {
    mLOG(platf::log_type::ERROR,
         "Texture file not found: \"%s\".",
         filename.cstr());
    return false;
  }

  gl::texture* activeTex = resRef->get();
  if (activeTex != NULL && resRef->m_nframes < 2 &&
      activeTex->texture_type() == rend::consts::TEXTURE_2D) {
    activeTex->apply_params(resRef->m_tex_params);
    const bool reloaded = activeTex->reload_from_file(textureFile);
    discardFile(textureFile);
    return reloaded;
  }

  discardFile(textureFile);

  structs::string* assetsFileSource = resRef->m_asset_file_source.is_empty()
                                        ? NULL
                                        : &resRef->m_asset_file_source;
  const structs::string* relPath = resRef->m_asset_relative_path.is_empty()
                                     ? NULL
                                     : &resRef->m_asset_relative_path;
  return load_texture(key,
                      filename,
                      assetsFileSource,
                      resRef->m_tex_params,
                      resRef->m_nframes,
                      resRef->m_ncols,
                      relPath);
}

bool
memstore::reload_asset_file(const structs::string& assetFileName)
{
  asset_file_node* node = find_asset_file_node(asset_tree_root, assetFileName);
  if (node == NULL) {
    return false;
  }

  asset_load_args largs;
  largs.store = this;
  largs.data_dirs = node->load_data_dirs;
  largs.is_reload = true;
  if (largs.data_dirs.is_empty()) {
    asset_load_args defaults;
    largs.data_dirs = defaults.data_dirs;
  }

  bool res = false;
  switch (node->file_type) {
    case asset_file_type::ASSETFILE_ASSETS:
    case asset_file_type::ASSETFILE_ASSETPACK:
      res = load_assets_file(assetFileName, largs, true);
      break;
    case asset_file_type::ASSETFILE_BIN: {
      for (_size bi = 0; bi < bins.size(); bi++) {
        data::bin* binEntry = bins.values()[bi];
        if (binEntry != NULL && binEntry->source_bin_file == assetFileName) {
          res = reload_bin(bins.keys()[bi]);
          break;
        }
      }
    } break;
    default:
      return false;
  }
  node->is_loaded_successfully = res;
  if (res) {
    sync_asset_file_mtime(node);
    sync_asset_file_subtree_mtimes(node);
  }
  return res;
}

bool
memstore::reload_asset_file_if_changed(const structs::string& assetFileName)
{
  asset_file_node* node = find_asset_file_node(asset_tree_root, assetFileName);
  if (node == NULL) {
    return false;
  }
  if (!asset_file_is_dirty(node)) {
    return false;
  }
  return reload_asset_file(assetFileName);
}

int
memstore::reload_all_asset_files()
{
  return reload_dirty_asset_files();
}

int
memstore::reload_dirty_asset_files()
{
  int count = 0;
  if (asset_tree_root == NULL) {
    return 0;
  }
  for (_size ci = 0; ci < asset_tree_root->children.size(); ++ci) {
    asset_file_node* child = asset_tree_root->children[ci];
    if (child->file_type != asset_file_type::ASSETFILE_ASSETS &&
        child->file_type != asset_file_type::ASSETFILE_ASSETPACK &&
        child->file_type != asset_file_type::ASSETFILE_BIN) {
      continue;
    }
    if (reload_dirty_asset_file_subtree(this, child)) {
      count++;
    }
  }
  if (count > 0) {
    memstore_refresh_live_consumers_after_reload();
  }
  return count;
}

void
memstore::refresh_live_consumers_after_reload()
{
  memstore_refresh_live_consumers_after_reload();
}

bool
memstore::register_bin_mesh(const structs::string& binId,
                            const structs::string& meshName,
                            ::scene::visual::mesh* mesh)
{
  data::bin* b = bin(binId);
  if (b == NULL || mesh == NULL || meshName.is_empty()) {
    return false;
  }
  const _size meshIdx = b->meshes.find_index(meshName);
  if (meshIdx == cNPOS) {
    b->meshes.set(meshName, mesh);
  } else {
    b->meshes.values()[meshIdx] = mesh;
  }
  const _size boundIdx = b->meshes.find_index(meshName);
  if (boundIdx == cNPOS) {
    return false;
  }
  mesh->binref = b;
  mesh->storeref = this;
  static_cast<memstore_resource*>(mesh)->id = boundIdx;
  return true;
}

// what an empty place in the textures or the materials is called
static structs::string
free_slot_key(_size at)
{
  char name[32] = {};
  platf::sprintf(name, "__free_%d", (int)at);
  return structs::string(name);
}

asset<gl::texture>*
memstore::new_texture_asset(const structs::string& key)
{
  asset<gl::texture>* made = new asset<gl::texture>();
  if (free_textures.size() > 0) {
    const _size at = free_textures[free_textures.size() - 1];
    free_textures.removeAt(free_textures.size() - 1);
    textures.rename(free_slot_key(at), key);
  }
  textures.set(key, made);
  bind_texture_asset(key, made);
  return made;
}

bool
memstore::add_texture(const structs::string& key, gl::texture* texture)
{
  if (key.getLength() == 0)
    return false;

  _size texIndex = textures.find_index(key);
  data::asset<gl::texture>* resRef = NULL;
  if (texIndex == cNPOS) {
    resRef = new_texture_asset(key);
  } else {
    resRef = textures.values()[texIndex];
  }

  texture->name = key;
  const bool loaded = resRef->reload(texture);
  if (loaded) {
    texture->set_usage_memstore_asset(resRef);
  }
  return loaded;
}

bool
memstore::release_runtime_texture(const structs::string& key)
{
  if (key.getLength() == 0) {
    return false;
  }

  _size texIndex = textures.find_index(key);
  if (texIndex == cNPOS) {
    return false;
  }

  asset<gl::texture>* resRef = textures.values()[texIndex];
  textures.set(key, NULL);
  textures.rename(key, free_slot_key(texIndex));
  free_textures.push_back(texIndex);
  mSAFE_DELETE(resRef);
  return true;
}

void
memstore::bind_texture_asset(const structs::string& key,
                             data::asset<gl::texture>* texAsset)
{
  texAsset->name = key;
  texAsset->resourceType = res_type::RESTYPE_TEXTURE;
  texAsset->storeref = this;
  texAsset->id = textures.find_index(key);
  gl::texture* tex = texAsset->get();
  if (tex != NULL) {
    tex->set_usage_memstore_asset(texAsset);
  }
}

bool
memstore::load_texture_font(const structs::string& key,
                            const structs::string& filename)
{
  if (key.getLength() == 0) {
    return false;
  }
  platf::file_ifc* file_ = platf::openFile(filename.cstr(), "rb");
  if (file_ == NULL) {
    return false;
  }

  stored_resource<gl::texture_font>** existing = texture_fonts[key];
  if (existing != NULL && *existing != NULL && (*existing)->get() != NULL) {
    const bool reloaded = (*existing)->get()->reload_from_file(file_);
    discardFile(file_);
    if (reloaded) {
      (*existing)->is_stale = false;
    }
    return reloaded;
  }

  emplace_stored(texture_fonts,
                 key,
                 new gl::texture_font(key.cstr(), file_),
                 res_type::RESTYPE_TEXTURE_FONT);
  stored_resource<gl::texture_font>** entry = texture_fonts[key];
  if (entry != NULL && *entry != NULL) {
    (*entry)->is_stale = false;
  }
  discardFile(file_);
  return true;
}

bool
memstore::load_shader_code(
  const structs::string& key,
  const structs::string& shadercodefname,
  const uint32 codetype,
  bool isInstanced,
  const structs::hashmap<structs::string, structs::string>& compileDefinesMap)
{
  if (key.getLength() == 0)
    return false;
  if (shader_codes[key] != NULL)
    return false;

  gl::shader_code* shadcode =
    new gl::shader_code(key, shadercodefname, codetype, compileDefinesMap);
  shadcode->is_for_instanced_rendering = isInstanced;
  shadcode->name = key;
  emplace_stored(shader_codes, key, shadcode, res_type::RESTYPE_SHADER_CODE);
  return true;
}

bool
memstore::load_shader_program(const structs::string& key,
                              gl::shader_code* vertcode,
                              gl::shader_code* fragcode)
{
  if (key.getLength() == 0)
    return false;
  if (shader_programs[key] != NULL)
    return false;

  gl::shader_program* shadprog_ = new gl::shader_program(key, vertcode, fragcode);
  shadprog_->name = key;
  emplace_stored(shader_programs,
                 key,
                 shadprog_,
                 res_type::RESTYPE_SHADER_PROGRAM);
  return true;
}

bool
memstore::load_shader(const structs::string& key,
                      gl::shader_program* renderprog,
                      gl::shader_program* shadowprog,
                      gl::shader_program* skinned_renderprog,
                      gl::shader_program* skinned_shadowprog)
{
  if (key.getLength() == 0)
    return false;
  if (shaders[key] != NULL)
    return false;

  gl::shader* shad_ = new gl::shader(
    key, renderprog, shadowprog, skinned_renderprog, skinned_shadowprog);
  shad_->name = key;
  emplace_stored(shaders, key, shad_, res_type::RESTYPE_SHADER);
  return true;
}

void
memstore::add_material(::scene::visual::material* material)
{
  // note: memstore becomes owner
  if (free_materials.size() > 0 && materials_map.find_index(material->name) == cNPOS) {
    const _size at = free_materials[free_materials.size() - 1];
    free_materials.removeAt(free_materials.size() - 1);
    materials_map.rename(free_slot_key(at), material->name);
  }
  materials_map.set(material->name, material);
  const _size matid = materials_map.find_index(material->name);

  material->id = matid;
  material->storeref = this;
  material->binref = NULL;

  // override material id, with memstore id
  // material->id= materials.size()-1;
}

bool
memstore::remove_material(const structs::string& name)
{
  const _size at = materials_map.find_index(name);
  if (at == cNPOS) {
    return false;
  }
  materials_map.set(name, NULL);
  materials_map.rename(name, free_slot_key(at));
  free_materials.push_back(at);
  return true;
}

const structs::string
memstore::get_resource_name(data::res_type resType, _size resId) const
{
  switch (resType) {
    case data::res_type::RESTYPE_MATERIAL: {
      auto it = materials_map.keyval(resId);
      return it.first; // Assuming the key is the name
    }
    case data::res_type::RESTYPE_TEXTURE: {
      auto it = textures.keyval(resId);
      return it.first; // Assuming the key is the name
    }
    case data::res_type::RESTYPE_SHADER: {
      return shaders.keyval(resId).first;
    }
    case data::res_type::RESTYPE_SHADER_CODE: {
      return shader_codes.keyval(resId).first;
    }
    case data::res_type::RESTYPE_SHADER_PROGRAM: {
      return shader_programs.keyval(resId).first;
    }
    case data::res_type::RESTYPE_TEXTURE_FONT: {
      return texture_fonts.keyval(resId).first;
    }
    case data::res_type::RESTYPE_UI_SCREEN: {
      return screens.keyval(resId).first;
    }
    case data::res_type::RESTYPE_MESHES:
    case data::res_type::RESTYPE_ANIMATIONS:
    case data::res_type::RESTYPE_CONTROLLERS: {
      return structs::string();
    }
    default:
      return structs::string(); // Return an empty string for unknown types
  }
}

asset_file_node* memstore::add_asset_file_to_load_tree(const structs::string& assetFileName, asset_file_type fileType, const structs::string& parentFileName)
{
  asset_file_node* parent = find_asset_file_node(asset_tree_root, parentFileName);
  if (parent == NULL) {
    parent = asset_tree_root; // the file of an og isn't in the tree
  }
  asset_file_node* res = new asset_file_node(assetFileName, fileType);
  parent->children.push_back(res);
  return res;
}

asset_file_node* memstore::find_asset_file_node(asset_file_node* from, const structs::string& name)
{
  if(name.is_empty()){
    return NULL;
  }
  if(from == NULL){
    from = asset_tree_root;
  }
  if (from->name == name) {
    return from;
  }
  for (auto child : from->children) {
    asset_file_node* result = find_asset_file_node(child, name);
    if (result) {
      return result;
    }
  }
  return NULL;
}

_size
memstore::bin_index(data::bin* bin) const
{
  if (bin == NULL) {
    return cNPOS;
  }
  auto it = bins.values().find(bin);
  if (it == bins.values().end()) {
    return cNPOS;
  }
  return it.index();
}

void
memstore::note_resource_bind(data::res_type type,
                             _size resid,
                             _size binIndex)
{
  m_usage.note(type, resid, binIndex);
}

bool
memstore::query_resource_used(data::res_type type,
                              _size resid,
                              _size binIndex) const
{
  return m_usage.query(type, resid, binIndex);
}

void
memstore::note_shader_bind(gl::shader* shader)
{
  if (shader == NULL) {
    return;
  }
  for (_size si = 0; si < shaders.size(); ++si) {
    stored_resource<gl::shader>* wrapper = shaders.values()[si];
    if (wrapper != NULL && wrapper->get() == shader) {
      wrapper->report_usage();
      return;
    }
  }
}

void
memstore::update_resource_usage()
{
  m_usage.finalize_frame();
}

}

#include "./memstore_queries_impl.h"
#include "./memstore_queries_impl_improved.h"