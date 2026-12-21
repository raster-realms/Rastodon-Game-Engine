#include "./assets.h"
#include "./memstore_asset_files_impl.h"
#include "../../settings.h"
#include "../objects/og/og_definition.h"

#define LARGS_VALID(largs) ASSERT(largs.store != NULL && !largs.data_dirs.is_empty())

namespace data {

asset_load_args::asset_load_args()
  : data_dirs({ global_settings->data_dir })
  , store(&data::memstore::global)
  , parent_filename(NULL_STR)
  , is_reload(false)
{
}

asset_load_args::asset_load_args(const asset_load_args& oth):
    data_dirs(oth.data_dirs),
    store(oth.store),
    parent_filename(oth.parent_filename),
    is_reload(oth.is_reload)
  {}


asset_load_args load_extra_include_dirs(data::json::object& assetsObj,
  const asset_load_args& largs)
{
  LARGS_VALID(largs);

  asset_load_args res= largs;

  if (assetsObj["include_dirs"].type() != data::json::value::TYPE_NIL) {
    data::json::array& includeDirsArr = assetsObj["include_dirs"].unwrap<data::json::array>();
    for (int i = 0; i < includeDirsArr.size(); i++) {
      if (includeDirsArr[i].type() != data::json::value::TYPE_STRING) {
        continue;
      }
      structs::string& dir = includeDirsArr[i].unwrap<structs::string>();
      if (res.data_dirs.find(dir) == res.data_dirs.end()) {
        res.data_dirs.push_back(dir);
      }
    }
  }

  return res;
}


static bool
asset_path_is_absolute(const char* path)
{
  if (path == NULL || path[0] == '\0') {
    return false;
  }
  if (path[0] == '/' || path[0] == '\\') {
    return true;
  }
  return path[1] == ':' &&
         ((path[0] >= 'A' && path[0] <= 'Z') ||
          (path[0] >= 'a' && path[0] <= 'z'));
}

static const char*
skip_leading_dot_slash(const char* path)
{
  if (path == NULL) {
    return path;
  }
  while (path[0] == '.' && (path[1] == '/' || path[1] == '\\')) {
    path += 2;
  }
  return path;
}

// "a/./b", "a//b" and "a/c/../b" become "a/b", so a file has one name only.
static void
collapse_redundant_path_dots(structs::string& path)
{
  char* s = path.cstr();
  if (s == NULL || s[0] == '\0') {
    return;
  }
  _size w = 0;
  for (_size r = 0; s[r] != '\0';) {
    const bool slash = s[r] == '/' || s[r] == '\\';
    if (slash && s[r + 1] == '.' &&
        (s[r + 2] == '/' || s[r + 2] == '\\' || s[r + 2] == '\0')) {
      r += 2;
      continue;
    }
    if (slash && (s[r + 1] == '/' || s[r + 1] == '\\') && w > 0) {
      r++;
      continue;
    }
    if (slash && s[r + 1] == '.' && s[r + 2] == '.' &&
        (s[r + 3] == '/' || s[r + 3] == '\\')) {
      // the folder before it goes away with it, unless that is a ".." too
      _size dir = w;
      while (dir > 0 && s[dir - 1] != '/' && s[dir - 1] != '\\') {
        dir--;
      }
      const _size len = w - dir;
      const bool isDots = (len == 1 && s[dir] == '.') ||
                          (len == 2 && s[dir] == '.' && s[dir + 1] == '.');
      if (len > 0 && s[w - 1] != ':' && !isDots) {
        w = dir;
        r += 4; // the slash before the folder stays
        continue;
      }
    }
    s[w++] = s[r++];
  }
  s[w] = '\0';
  path.recomputeGetLength();
}

static void
ensure_trailing_slash(structs::string& dir)
{
  if (dir.getLength() == 0) {
    return;
  }
  const char last = dir.cstr()[dir.getLength() - 1];
  if (last != '/' && last != '\\') {
    dir += "/";
  }
}

static void
normalize_dir(structs::string& dir)
{
  collapse_redundant_path_dots(dir);
  ensure_trailing_slash(dir);
}

static structs::string
normalize_file_path(const structs::string& path)
{
  structs::string out = path;
  const char* skipped = skip_leading_dot_slash(out.cstr());
  if (skipped != out.cstr()) {
    out = structs::string(skipped);
  }
  collapse_redundant_path_dots(out);
  return out;
}

static structs::string
resolve_preload_path(const structs::string& assetFileName,
                     const structs::string& preloadName)
{
  const char* name = skip_leading_dot_slash(preloadName.cstr());
  if (asset_path_is_absolute(name)) {
    return normalize_file_path(structs::string(name));
  }
  structs::string dir = platf::file_get_dir(assetFileName.cstr());
  normalize_dir(dir);
  return normalize_file_path(dir + name);
}

static bool
is_og_file(const structs::string& path)
{
  const _size len = path.getLength();
  return len > 3 && platf::strncmp(path.cstr() + len - 3, ".og", 3) == 0;
}

static data::json::array*
preload_array(data::json::object& assetsObj)
{
  if (assetsObj["preloads"].type() == data::json::value::TYPE_ARRAY) {
    return &assetsObj["preloads"].unwrap<data::json::array>();
  }
  if (assetsObj["includes"].type() == data::json::value::TYPE_ARRAY) {
    return &assetsObj["includes"].unwrap<data::json::array>();
  }
  return NULL;
}

// The kinds of assets, in the order they are loaded. All are arrays.
struct asset_kind
{
  const char* key;
  bool (*load)(data::json::object& assetsObj, const asset_load_args& largs);
};

static const asset_kind ASSET_KINDS[] = {
  { "shadercodes", load_shadercodes }, { "shaderprograms", load_shaderprogs },
  { "shaders", load_shaders },         { "meshes", load_meshes },
  { "textures", load_textures },       { "fonts", load_fonts },
  { "materials", load_materials },     { "meshes", bind_mesh_materials },
  { "bins", load_bins },
  { "ui_screens", load_ui_screens },
};
static const int NUM_ASSET_KINDS = sizeof(ASSET_KINDS) / sizeof(ASSET_KINDS[0]);

// Loads what an asset file (or the asset part of an og) lists: the files it
// preloads, then its own assets one by one, then the objects of preloaded ogs.
class asset_object_task : public load_task
{
public:
  asset_object_task(data::json::object& assetsObj,
                    const structs::string& assetFileName,
                    const structs::list<structs::string>& openFiles,
                    const asset_load_args& largs,
                    bool isReload)
    : m_obj(assetsObj)
    , m_file_name(assetFileName)
    , m_open_files(openFiles)
    , m_largs(largs)
    , m_is_reload(isReload)
    , m_any_loaded(false)
    , m_preload(0)
    , m_kind(0)
    , m_entry(0)
    , m_og(0)
    , m_waiting(false)
  {
    LARGS_VALID(largs);
    if (m_open_files.size() == 0 && assetFileName.getLength() > 0) {
      m_open_files.push_back(assetFileName);
    }
  }

  bool step(load_steps& steps) override
  {
    if (m_waiting) {
      m_waiting = false;
      if (!steps.last_ok) {
        return fail();
      }
    }

    data::json::array* preloads = preload_array(m_obj);
    while (preloads != NULL && m_preload < (int)preloads->size()) {
      data::json::value& preload = (*preloads)[m_preload++];
      if (preload.type() == data::json::value::TYPE_STRING) {
        return start_preload(steps, preload.unwrap<structs::string>());
      }
    }

    while (m_kind < NUM_ASSET_KINDS) {
      if (load_next_asset(ASSET_KINDS[m_kind])) {
        return true;
      }
      m_kind++;
      m_entry = 0;
    }

    // The objects come last, they can use the assets of this file. A changed
    // file is not read again here: live instances still point at the old one,
    // the next spawn picks up the change.
    while (m_og < (int)m_ogs.size() && !m_is_reload) {
      load_task* ogTask =
        og_definition::new_load_task(m_ogs[m_og++], false, steps);
      if (ogTask != NULL) {
        steps.push(ogTask);
        m_waiting = true;
        return true;
      }
    }
    ok = m_any_loaded;
    return false;
  }

private:
  bool fail()
  {
    ok = false;
    return false;
  }

  bool start_preload(load_steps& steps, const structs::string& preloadName)
  {
    const structs::string fullPath =
      resolve_preload_path(m_file_name, preloadName);

    if (m_preloaded.find(fullPath) != m_preloaded.end()) {
      mLOG_FATAL("Duplicate preload in asset file \"%s\".",
                 m_file_name.cstr());
      return fail();
    }
    m_preloaded.push_back(fullPath);

    if (m_open_files.find(fullPath) != m_open_files.end()) {
      mLOG_FATAL("Loop detected in preloads of asset file \"%s\".",
                 m_file_name.cstr());
      return fail();
    }

    if (!platf::fileExists(fullPath.cstr())) {
      mLOG_FATAL("Preload file \"%s\" is not found!", fullPath.cstr());
      return fail();
    }

    structs::list<structs::string> openFiles = m_open_files;
    openFiles.push_back(fullPath);

    asset_load_args childArgs = m_largs;
    childArgs.parent_filename = m_file_name;
    childArgs.is_reload = m_is_reload;

    if (is_og_file(fullPath)) {
      m_ogs.push_back(fullPath);
    }
    steps.push(
      new_load_assets_file_task(fullPath, openFiles, childArgs, m_is_reload));
    m_waiting = true;
    return true;
  }

  // False when there is nothing left of this kind.
  bool load_next_asset(const asset_kind& kind)
  {
    if (m_is_reload) {
      // at once, the loader compares the whole list with what it has
      if (m_entry++ > 0) {
        return false;
      }
      m_any_loaded |= kind.load(m_obj, m_largs);
      return true;
    }

    data::json::value& entries = m_obj[kind.key];
    const int count = entries.type() == data::json::value::TYPE_ARRAY
                        ? (int)entries.unwrap<data::json::array>().size()
                        : 0;
    if (m_entry >= count) {
      m_any_loaded |= m_entry == count; // no entry failed
      return false;
    }
    data::json::object one;
    one[kind.key] = data::json::array();
    one[kind.key].unwrap<data::json::array>().push(entries[m_entry]);
    // what is left of this kind is skipped after a failure
    m_entry = kind.load(one, m_largs) ? m_entry + 1 : count + 1;
    return true;
  }

  data::json::object& m_obj;
  structs::string m_file_name;
  structs::list<structs::string> m_open_files; // to find files in a loop
  asset_load_args m_largs;
  bool m_is_reload;
  bool m_any_loaded;

  structs::list<structs::string> m_preloaded;
  structs::list<structs::string> m_ogs;
  int m_preload, m_kind, m_entry, m_og; // the next one of each
  bool m_waiting; // for a task pushed by this one
};

// Opens an asset file and loads what is in it.
class asset_file_task : public load_task
{
public:
  asset_file_task(const structs::string& fileName,
                  const structs::list<structs::string>& openFiles,
                  const asset_load_args& largs,
                  bool isReload)
    : m_file_name(fileName)
    , m_open_files(openFiles)
    , m_largs(largs)
    , m_is_reload(isReload)
    , m_obj(NULL)
    , m_node(NULL)
  {
    LARGS_VALID(largs);
  }
  ~asset_file_task() { mSAFE_DELETE(m_obj); }

  bool step(load_steps& steps) override
  {
    if (m_obj == NULL) {
      ok = open();
      if (ok) {
        steps.push(new_load_assets_task(
          *m_obj, m_file_name, m_open_files, m_largs, m_is_reload));
      }
      return ok;
    }

    ok = steps.last_ok;
    m_node->is_loaded_successfully = ok;
    if (ok) {
      if (m_is_reload) {
        mark_removed_preloads_stale();
      }
      sync_asset_file_mtime(m_node);
      sync_asset_file_subtree_mtimes(m_node);
    }
    return false;
  }

private:
  bool open()
  {
    if (!platf::fileExists(m_file_name.cstr())) {
      mLOG_FATAL("Assets file \"%s\" is not found!", m_file_name.cstr());
      return false;
    }

    if (m_is_reload) {
      m_node = m_largs.store->find_asset_file_node(
        m_largs.store->asset_tree_root, m_file_name);
      if (m_node == NULL) {
        return false;
      }
    } else {
      m_node = m_largs.store->add_asset_file_to_load_tree(
        m_file_name, asset_file_type::ASSETFILE_ASSETS, m_largs.parent_filename);
    }

    data::json::parse_file(m_file_name.cstr(), m_obj);
    if (m_obj == NULL) {
      return false;
    }

    if (m_is_reload) {
      m_largs.data_dirs = m_node->load_data_dirs;
    } else {
      m_largs = load_extra_include_dirs(*m_obj, m_largs);
      for (int di = 0; di < m_largs.data_dirs.size(); ++di) {
        normalize_dir(m_largs.data_dirs[di]);
      }
      structs::string fileDir = platf::file_get_dir(m_file_name.cstr());
      normalize_dir(fileDir);
      if (!fileDir.is_empty() &&
          m_largs.data_dirs.find(fileDir) == m_largs.data_dirs.end()) {
        m_largs.data_dirs.push_back(fileDir);
      }
      m_node->load_data_dirs = m_largs.data_dirs;
    }
    m_largs.parent_filename = m_file_name;
    m_largs.is_reload = m_is_reload;
    return true;
  }

  void mark_removed_preloads_stale()
  {
    structs::hashmap<structs::string, bool> includedPaths(32);
    data::json::array* preloads = preload_array(*m_obj);
    for (int i = 0; preloads != NULL && i < (int)preloads->size(); ++i) {
      if ((*preloads)[i].type() == data::json::value::TYPE_STRING) {
        includedPaths.set(
          resolve_preload_path(m_file_name,
                               (*preloads)[i].unwrap<structs::string>()),
          true);
      }
    }
    mark_pack_removed_includes_stale(m_largs.store, m_node, includedPaths);
  }

  structs::string m_file_name;
  structs::list<structs::string> m_open_files;
  asset_load_args m_largs;
  bool m_is_reload;
  data::json::object* m_obj;
  asset_file_node* m_node;
};

load_task*
new_load_assets_task(data::json::object& assetsObj,
                     const structs::string& assetFileName,
                     const structs::list<structs::string>& openFiles,
                     const asset_load_args& largs,
                     bool isReload)
{
  return new asset_object_task(
    assetsObj, assetFileName, openFiles, largs, isReload);
}

load_task*
new_load_assets_file_task(const structs::string& assetsFilename,
                          const structs::list<structs::string>& openFiles,
                          const asset_load_args& largs,
                          bool isReload)
{
  return new asset_file_task(assetsFilename, openFiles, largs, isReload);
}

bool
load_assets_object(data::json::object& assetsObj,
                   const structs::string& assetFileName,
                   const structs::list<structs::string>& openFiles,
                   const asset_load_args& largs,
                   bool isReload)
{
  load_steps steps;
  steps.push(new_load_assets_task(
    assetsObj, assetFileName, openFiles, largs, isReload));
  return steps.run();
}

bool
load_assets_file(const structs::string& assetsFilename,
                 const asset_load_args& largs,
                 bool isReload)
{
  load_steps steps;
  steps.push(new_load_assets_file_task(
    assetsFilename, structs::list<structs::string>(), largs, isReload));
  return steps.run();
}

structs::string
try_resolve_asset_full_filename(
  const structs::string& assetFilename,
  const structs::list<structs::string>& data_dirs)
{
  if (assetFilename.is_empty()) {
    return NULL_STR;
  }

  const structs::string normalizedName = normalize_file_path(assetFilename);
  if (platf::fileExists(assetFilename.cstr())) {
    return normalize_file_path(assetFilename);
  }
  if (normalizedName != assetFilename &&
      platf::fileExists(normalizedName.cstr())) {
    return normalizedName;
  }

  structs::string resolvedFilename;
  bool fileFound = false;

  for (int i = 0; i < data_dirs.size(); ++i) {
    structs::string dir = data_dirs[i];
    normalize_dir(dir);
    const structs::string fullPath =
      normalize_file_path(dir + normalizedName.cstr());
    if (!platf::fileExists(fullPath.cstr())) {
      continue;
    }
    if (fileFound && resolvedFilename != fullPath) {
      return NULL_STR;
    }
    resolvedFilename = fullPath;
    fileFound = true;
  }

  return fileFound ? resolvedFilename : NULL_STR;
}

structs::string
resolve_asset_full_filename(const structs::string& assetFilename,
                            const asset_load_args& largs)
{
  LARGS_VALID(largs);

  const structs::string resolved =
    try_resolve_asset_full_filename(assetFilename, largs.data_dirs);
  if (resolved.is_empty()) {
    mLOG(platf::log_type::WARNING,
         "Asset file not found: %s",
         assetFilename.cstr());
  }
  return resolved;
}


}

#include "./assets_bins_reload_impl.h"
#include "./assets_bins_impl.h"
#include "./assets_materials_impl.h"
#include "./assets_meshes_impl.h"
#include "./assets_shaders_impl.h"
#include "./assets_textures_impl.h"
#include "./assets_ui_impl.h"

#undef LARGS_VALID