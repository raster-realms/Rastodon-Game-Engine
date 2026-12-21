#ifndef ENGINE_DATA_ASSET_DOCUMENT_ASSET_DOCUMENT_H_
#define ENGINE_DATA_ASSET_DOCUMENT_ASSET_DOCUMENT_H_

#include <stddef.h>

namespace data {
namespace json {
class object;
}
}

namespace data {

// "mesh/name" is a mesh of the asset document, "mesh/name.m3d" is a file
bool is_mesh_asset_url(const char* path);

enum
{
  ASSET_DOC_SEL_NONE = 0,
  ASSET_DOC_SEL_PRELOAD,
  ASSET_DOC_SEL_TEXTURE,
  ASSET_DOC_SEL_CODE,
  ASSET_DOC_SEL_PROG,
  ASSET_DOC_SEL_SHADER,
  ASSET_DOC_SEL_MATERIAL,
  ASSET_DOC_SEL_MESH
};

enum
{
  ASSET_EDITOR_MAX_PRELOADS = 64,
  ASSET_EDITOR_MAX_TEXTURES = 256,
  ASSET_EDITOR_MAX_MESHES = 256,
  ASSET_EDITOR_MAX_MESH_PARTS = 64,
  ASSET_EDITOR_MAX_CODES = 256,
  ASSET_EDITOR_MAX_CODE_DEFINES = 16,
  ASSET_EDITOR_MAX_PROGS = 128,
  ASSET_EDITOR_MAX_SHADERS = 128,
  ASSET_SHADER_DEFINE_KEY = 64,
  ASSET_SHADER_DEFINE_VAL = 64
};

struct asset_preload_entry
{
  char path[512];
  bool implicit;
};

struct asset_mesh_entry
{
  char name[128];
  char file[512];
  char url[512];
  char origin[512];
  bool fix_up_axis;
  // the material of each part, in the order of the file; empty for a part that
  // uses the material with the name it has in the file
  char materials[ASSET_EDITOR_MAX_MESH_PARTS][128];
};

struct asset_texture_entry
{
  char name[128];
  char file[512];
  char origin[512];
  int nframes;
  int ncols;
  int wrapS;
  int wrapT;
  int minFilter;
  int magFilter;
  float crop[4];
  float tile[2];
};

struct asset_shader_define_entry
{
  char key[ASSET_SHADER_DEFINE_KEY];
  char value[ASSET_SHADER_DEFINE_VAL];
};

struct asset_shader_code_entry
{
  char name[128];
  char file[512];
  char type[8];
  char origin[512];
  asset_shader_define_entry defines[ASSET_EDITOR_MAX_CODE_DEFINES];
  int defineCount;
  bool instancedRendering;
};

struct asset_shader_prog_entry
{
  char name[128];
  char vertcode[128];
  char fragRender[128];
  char fragShadow[128];
  char shadowVert[128];
  char origin[512];
};

struct asset_shader_entry
{
  char name[128];
  char renderprog[128];
  char shadowprog[128];
  char skinned_renderprog[128];
  char skinned_shadowprog[128];
  char origin[512];
  bool internal;
};

struct asset_document_materials_iface
{
  void* user;
  void (*read_from_object)(void* user, json::object& root);
  void (*write_to_object)(void* user, json::object& root);
  void (*strip_imported)(void* user);
  void (*append_from_object)(void* user, json::object& o, const char* origin);
  void (*sync_doc_path)(void* user, const char* path);
  void (*propagate_resource_rename)(void* user,
                                      int selKind,
                                      const char* oldName,
                                      const char* newName);
  bool (*texture_is_used)(void* user, const char* name);
  bool (*shader_is_used)(void* user, const char* name);
  bool (*name_exists)(void* user, const char* name);
};

struct asset_document_hooks
{
  void* user;
  bool (*uses_resource)(int selKind, const char* name, void* user);
  void (*propagate_rename)(int selKind,
                           const char* oldName,
                           const char* newName,
                           void* user);
  void (*after_rename_apply)(int selKind,
                             const char* oldName,
                             const char* newName,
                             void* user);
};

class asset_document
{
public:
  char path[512];
  char browseDir[512];
  asset_preload_entry preloads[ASSET_EDITOR_MAX_PRELOADS];
  int preloadCount;
  asset_texture_entry textures[ASSET_EDITOR_MAX_TEXTURES];
  int textureCount;
  asset_mesh_entry meshes[ASSET_EDITOR_MAX_MESHES];
  int meshCount;
  asset_shader_code_entry codes[ASSET_EDITOR_MAX_CODES];
  int codeCount;
  asset_shader_prog_entry progs[ASSET_EDITOR_MAX_PROGS];
  int progCount;
  asset_shader_entry shaders[ASSET_EDITOR_MAX_SHADERS];
  int shaderCount;
  asset_document_materials_iface materials_iface;
  asset_document_hooks hooks;
  int pendingRenameKind;
  char pendingRenameOld[128];
  char pendingRenameNew[128];
  bool dirty;

  void init(const char* browseDir = NULL);
  void clear_catalog();
  bool read_from_object(json::object& root);
  void write_to_object(json::object& root) const;
  bool load_file(const char* path);
  bool save_file(const char* path);
  void refresh_imports();
  bool add_preload(const char* path);
  bool has_preload(const char* path) const;
  bool preload_would_cycle(const char* path) const;
  void sync_doc_path();
  void to_stored_path(const char* origin,
                      const char* inPath,
                      char* out,
                      int outSize) const;
  static void path_to_stored(const char* docPath,
                             const char* browseDir,
                             const char* origin,
                             const char* inPath,
                             char* out,
                             int outSize);
  void format_resource_label(const char* name,
                             const char* origin,
                             const char* storedPath,
                             char* out,
                             int outSize) const;
  bool mesh_ref_matches_name(const char* meshName, const char* ref) const;
  bool resource_is_used(int selKind, const char* name) const;
  void track_rename_name(int selKind, int selIndex, const char* name);
  void rename_resource(int selKind,
                       const char* newName,
                       void (*on_mesh_renamed)(asset_document& doc) = NULL);
  void apply_runtime();
  void resolve_entry_file(const char* origin,
                          const char* file,
                          char* out,
                          int outSize) const;
  void resolve_doc_path(const char* file, char* out, int outSize) const;
  bool has_doc_path() const;
  void sync_mesh_entry_url(asset_mesh_entry& e);
};

} // namespace data

#endif
