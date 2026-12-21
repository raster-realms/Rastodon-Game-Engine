#include <engine/data/asset_document/asset_document.h>

#include <engine/data/json/jsmnpp.h>
#include <engine/data/memstore/assets.h>
#include <engine/game/game.h>
#include <engine/macros.h>
#include <engine/platf.h>
#include <engine/settings.h>

#include <stdio.h>
#include <string.h>

namespace data {

bool
is_mesh_asset_url(const char* path)
{
  if (path == NULL || strncmp(path, "mesh/", 5) != 0) {
    return false;
  }
  const size_t len = strlen(path);
  return len < 4 || strcmp(path + len - 4, ".m3d") != 0;
}

namespace {

static void
sync_mesh_entry_url_impl(asset_document& doc, asset_mesh_entry& e);

static void
append_bootstrap_preloads(asset_document& doc);

static void
read_materials_from_object(asset_document& doc, json::object& root);

static void
write_materials_to_object(const asset_document& doc, json::object& root);

static void
append_material_from_object(asset_document& doc,
                            json::object& o,
                            const char* origin);

static void
drop_self_implicit_preloads(asset_document& doc);

static void
refresh_imported(asset_document& doc);

static void
clear_catalog_impl(asset_document& doc);

static void
copyBounded(char* dst, int dstSize, const char* src)
{
  if (dst == NULL || dstSize <= 0) {
    return;
  }
  dst[0] = '\0';
  if (src == NULL) {
    return;
  }
  strncpy(dst, src, (size_t)dstSize - 1);
  dst[dstSize - 1] = '\0';
}

static const char*
fileLabel(const char* path)
{
  if (path == NULL || path[0] == '\0') {
    return "(none)";
  }
  const char* name = path;
  for (const char* p = path; *p != '\0'; ++p) {
    if (*p == '\\' || *p == '/') {
      name = p + 1;
    }
  }
  return name[0] != '\0' ? name : path;
}

static void
parentDir(const char* path, char* out, int outSize)
{
  copyBounded(out, outSize, path);
  char* last = NULL;
  for (char* p = out; *p != '\0'; ++p) {
    if (*p == '\\' || *p == '/') {
      last = p;
    }
  }
  if (last != NULL) {
    *last = '\0';
  }
}

static void
joinPath(char* out, int outSize, const char* dir, const char* file)
{
  if (file != NULL) {
    while (file[0] == '.' && (file[1] == '/' || file[1] == '\\')) {
      file += 2;
    }
  }
  if (file != NULL && (file[0] == '/' || file[0] == '\\' ||
                       (file[0] != '\0' && file[1] == ':'))) {
    copyBounded(out, outSize, file);
    return;
  }
  if (dir == NULL || dir[0] == '\0') {
    copyBounded(out, outSize, file);
    return;
  }
  copyBounded(out, outSize, dir);
  const int n = (int)strlen(out);
  if (n <= 0) {
    copyBounded(out, outSize, file);
    return;
  }
  if (out[n - 1] != '/' && out[n - 1] != '\\' && n + 1 < outSize) {
#if ENV_PLATF == cENV_WIN
    out[n] = '\\';
#else
    out[n] = '/';
#endif
    out[n + 1] = '\0';
  }
  strncat(out, file != NULL ? file : "", (size_t)outSize - strlen(out) - 1);
}

static bool
pathEq(const char* a, const char* b)
{
  if (a == NULL || b == NULL) {
    return a == b;
  }
#if ENV_PLATF == cENV_WIN
  return _stricmp(a, b) == 0;
#else
  return strcmp(a, b) == 0;
#endif
}

static bool
isAbsolutePath(const char* path)
{
  if (path == NULL || path[0] == '\0') {
    return false;
  }
  if (path[0] == '/' || path[0] == '\\') {
    return true;
  }
#if ENV_PLATF == cENV_WIN
  return path[1] == ':';
#else
  return false;
#endif
}

static void
normalizeSlashes(char* path)
{
  if (path == NULL) {
    return;
  }
  for (char* p = path; *p != '\0'; ++p) {
    if (*p == '\\') {
      *p = '/';
    }
  }
}

static void
resolve_entry_file_impl(const asset_document& doc,
                 const char* origin,
                 const char* file,
                 char* out,
                 int outSize);

static int
pathCmpChar(char a, char b)
{
  if (a == '\\') {
    a = '/';
  }
  if (b == '\\') {
    b = '/';
  }
#if ENV_PLATF == cENV_WIN
  if (a >= 'A' && a <= 'Z') {
    a = (char)(a - 'A' + 'a');
  }
  if (b >= 'A' && b <= 'Z') {
    b = (char)(b - 'A' + 'a');
  }
#endif
  return (unsigned char)a - (unsigned char)b;
}

static bool
pathPrefixEq(const char* path, const char* prefix, int prefixLen)
{
  for (int i = 0; i < prefixLen; ++i) {
    if (path[i] == '\0') {
      return false;
    }
    if (pathCmpChar(path[i], prefix[i]) != 0) {
      return false;
    }
  }
  return path[prefixLen] == '\0' || path[prefixLen] == '/' || path[prefixLen] == '\\';
}

static int
pathPartCount(const char* path, char* scratch, int scratchSize)
{
  if (path == NULL || path[0] == '\0') {
    scratch[0] = '\0';
    return 0;
  }
  copyBounded(scratch, scratchSize, path);
  normalizeSlashes(scratch);
  int count = 0;
  char* ctx = NULL;
#if ENV_PLATF == cENV_WIN
  char* tok = strtok_s(scratch, "/", &ctx);
#else
  char* tok = strtok(scratch, "/");
#endif
  while (tok != NULL) {
    if (tok[0] != '\0' && !(tok[0] == '.' && tok[1] == '\0')) {
      ++count;
    }
#if ENV_PLATF == cENV_WIN
    tok = strtok_s(NULL, "/", &ctx);
#else
    tok = strtok(NULL, "/");
#endif
  }
  return count;
}

static void
pathPartAt(const char* path,
           char* scratch,
           int scratchSize,
           int index,
           char* out,
           int outSize)
{
  out[0] = '\0';
  if (index < 0) {
    return;
  }
  copyBounded(scratch, scratchSize, path);
  normalizeSlashes(scratch);
  int count = 0;
  char* ctx = NULL;
#if ENV_PLATF == cENV_WIN
  char* tok = strtok_s(scratch, "/", &ctx);
#else
  char* tok = strtok(scratch, "/");
#endif
  while (tok != NULL) {
    if (tok[0] != '\0' && !(tok[0] == '.' && tok[1] == '\0')) {
      if (count == index) {
        copyBounded(out, outSize, tok);
        return;
      }
      ++count;
    }
#if ENV_PLATF == cENV_WIN
    tok = strtok_s(NULL, "/", &ctx);
#else
    tok = strtok(NULL, "/");
#endif
  }
}

static void
resolve_to_absolute_path(const asset_document* doc,
                      const char* docPath,
                      const char* browseDir,
                      const char* origin,
                      const char* inPath,
                      char* out,
                      int outSize)
{
  out[0] = '\0';
  if (inPath == NULL || inPath[0] == '\0') {
    return;
  }
  if (isAbsolutePath(inPath)) {
    copyBounded(out, outSize, inPath);
    normalizeSlashes(out);
    return;
  }
  if (doc != NULL) {
    resolve_entry_file_impl(*doc, origin, inPath, out, outSize);
    if (out[0] != '\0') {
      normalizeSlashes(out);
      return;
    }
  }
  char dir[512];
  if (docPath != NULL && docPath[0] != '\0') {
    parentDir(docPath, dir, (int)sizeof(dir));
  } else if (browseDir != NULL && browseDir[0] != '\0') {
    copyBounded(dir, (int)sizeof(dir), browseDir);
  } else {
    copyBounded(out, outSize, inPath);
    normalizeSlashes(out);
    return;
  }
  joinPath(out, outSize, dir, inPath);
  normalizeSlashes(out);
}

static void
relativizeFromDir(const char* fromDir, const char* toAbs, char* out, int outSize)
{
  out[0] = '\0';
  if (toAbs == NULL || toAbs[0] == '\0') {
    return;
  }
  char dir[512];
  char target[512];
  copyBounded(dir, (int)sizeof(dir), fromDir != NULL ? fromDir : "");
  copyBounded(target, (int)sizeof(target), toAbs);
  normalizeSlashes(dir);
  normalizeSlashes(target);

  const int dirLen = (int)strlen(dir);
  if (dirLen > 0 && pathPrefixEq(target, dir, dirLen)) {
    const char* tail = target + dirLen;
    while (*tail == '/') {
      ++tail;
    }
    copyBounded(out, outSize, tail);
    return;
  }

  char dirScratch[512];
  char targetScratch[512];
  const int dirCount = pathPartCount(dir, dirScratch, (int)sizeof(dirScratch));
  const int targetCount =
    pathPartCount(target, targetScratch, (int)sizeof(targetScratch));
  int common = 0;
  while (common < dirCount && common < targetCount) {
    char a[128];
    char b[128];
    pathPartAt(dir, dirScratch, (int)sizeof(dirScratch), common, a, (int)sizeof(a));
    pathPartAt(
      target, targetScratch, (int)sizeof(targetScratch), common, b, (int)sizeof(b));
#if ENV_PLATF == cENV_WIN
    if (_stricmp(a, b) != 0) {
      break;
    }
#else
    if (strcmp(a, b) != 0) {
      break;
    }
#endif
    ++common;
  }

  char rel[512];
  rel[0] = '\0';
  for (int i = common; i < dirCount; ++i) {
    strncat(rel, "../", sizeof(rel) - strlen(rel) - 1);
  }
  for (int i = common; i < targetCount; ++i) {
    char part[128];
    pathPartAt(
      target, targetScratch, (int)sizeof(targetScratch), i, part, (int)sizeof(part));
    if (rel[0] != '\0' && rel[strlen(rel) - 1] != '/') {
      strncat(rel, "/", sizeof(rel) - strlen(rel) - 1);
    }
    strncat(rel, part, sizeof(rel) - strlen(rel) - 1);
  }
  if (rel[0] != '\0') {
    copyBounded(out, outSize, rel);
    return;
  }
  copyBounded(out, outSize, target);
}

static void
path_to_stored_impl(const asset_document* doc,
                 const char* docPath,
                 const char* browseDir,
                 const char* origin,
                 const char* inPath,
                 char* out,
                 int outSize)
{
  out[0] = '\0';
  if (inPath == NULL || inPath[0] == '\0') {
    return;
  }
  if (is_mesh_asset_url(inPath)) {
    copyBounded(out, outSize, inPath);
    return;
  }
  if (strncmp(inPath, "embedded:", 9) == 0) {
    copyBounded(out, outSize, inPath);
    return;
  }

  char normalized[512];
  copyBounded(normalized, (int)sizeof(normalized), inPath);
  normalizeSlashes(normalized);

  if (docPath == NULL || docPath[0] == '\0') {
    copyBounded(out, outSize, normalized);
    return;
  }

  if (!isAbsolutePath(normalized) && strchr(normalized, '/') == NULL &&
      strchr(normalized, '\\') == NULL) {
    copyBounded(out, outSize, normalized);
    return;
  }

  char absPath[512];
  resolve_to_absolute_path(
    doc, docPath, browseDir, origin, normalized, absPath, (int)sizeof(absPath));

  char docDir[512];
  parentDir(docPath, docDir, (int)sizeof(docDir));
  normalizeSlashes(docDir);

  char rel[512];
  relativizeFromDir(docDir, absPath, rel, (int)sizeof(rel));
  if (rel[0] != '\0') {
    copyBounded(out, outSize, rel);
    normalizeSlashes(out);
    return;
  }
  copyBounded(out, outSize, normalized);
}

static void
sync_material_doc_path_impl(asset_document& doc)
{
  if (doc.materials_iface.sync_doc_path != NULL) {
    doc.materials_iface.sync_doc_path(doc.materials_iface.user, doc.path);
  }
}

static void
normalize_stored_paths_impl(asset_document& doc)
{
  if (doc.path[0] == '\0') {
    return;
  }
  for (int i = 0; i < doc.preloadCount; ++i) {
    if (doc.preloads[i].implicit) {
      continue;
    }
    char stored[512];
    path_to_stored_impl(&doc,
                     doc.path,
                     doc.browseDir,
                     NULL,
                     doc.preloads[i].path,
                     stored,
                     (int)sizeof(stored));
    copyBounded(doc.preloads[i].path, (int)sizeof(doc.preloads[i].path), stored);
  }
  for (int i = 0; i < doc.textureCount; ++i) {
    if (doc.textures[i].origin[0] != '\0') {
      continue;
    }
    char stored[512];
    path_to_stored_impl(&doc,
                     doc.path,
                     doc.browseDir,
                     doc.textures[i].origin,
                     doc.textures[i].file,
                     stored,
                     (int)sizeof(stored));
    copyBounded(doc.textures[i].file, (int)sizeof(doc.textures[i].file), stored);
  }
  for (int i = 0; i < doc.meshCount; ++i) {
    if (doc.meshes[i].origin[0] != '\0') {
      continue;
    }
    char stored[512];
    path_to_stored_impl(&doc,
                     doc.path,
                     doc.browseDir,
                     doc.meshes[i].origin,
                     doc.meshes[i].file,
                     stored,
                     (int)sizeof(stored));
    copyBounded(doc.meshes[i].file, (int)sizeof(doc.meshes[i].file), stored);
    sync_mesh_entry_url_impl(doc, doc.meshes[i]);
  }
  for (int i = 0; i < doc.codeCount; ++i) {
    if (doc.codes[i].origin[0] != '\0') {
      continue;
    }
    char stored[512];
    path_to_stored_impl(&doc,
                     doc.path,
                     doc.browseDir,
                     doc.codes[i].origin,
                     doc.codes[i].file,
                     stored,
                     (int)sizeof(stored));
    copyBounded(doc.codes[i].file, (int)sizeof(doc.codes[i].file), stored);
  }
}

static const asset_texture_entry*
findTextureByName(const asset_document& doc, const char* name)
{
  if (name == NULL || name[0] == '\0') {
    return NULL;
  }
  for (int i = 0; i < doc.textureCount; ++i) {
    if (strcmp(doc.textures[i].name, name) == 0) {
      return &doc.textures[i];
    }
  }
  return NULL;
}

static void
format_resource_label_impl(const asset_document& doc,
                        const char* name,
                        const char* origin,
                        const char* storedPath,
                        char* out,
                        int outSize)
{
  const char* n = (name != NULL && name[0] != '\0') ? name : "(unnamed)";
  if (origin != NULL && origin[0] != '\0') {
    snprintf(out, (size_t)outSize, "%s  [%s]", n, fileLabel(origin));
    return;
  }
  if (doc.path[0] == '\0' || storedPath == NULL || storedPath[0] == '\0') {
    copyBounded(out, outSize, n);
    return;
  }
  char rel[512];
  path_to_stored_impl(
    &doc, doc.path, doc.browseDir, origin, storedPath, rel, (int)sizeof(rel));
  if (rel[0] == '\0') {
    copyBounded(out, outSize, n);
    return;
  }
  snprintf(out, (size_t)outSize, "%s  [%s]", n, rel);
}

static bool
writeJsonFile(const char* path, const json::object& root)
{
  if (path == NULL || path[0] == '\0') {
    return false;
  }
  platf::ensure_directory_for_file(path);
  platf::file_ifc* file = platf::openFile(path, "w");
  if (file == NULL) {
    return false;
  }
  structs::string jsonStr =
    json::serialize(root, json::serialization_args(' ', '\n'));
  jsonStr += '\n';
  const _size n =
    file->write((void*)jsonStr.cstr(), 1, jsonStr.getLength());
  platf::discardFile(file);
  return n == jsonStr.getLength();
}

static void
readStringField(json::object& obj, const char* key, char* dst, int dstSize)
{
  if (obj[key].type() == json::value::TYPE_STRING) {
    copyBounded(dst, dstSize, obj[key].unwrap<structs::string>().cstr());
  }
}

static bool
preloadWalkCycle(const char* filePath, structs::list<structs::string>& stack)
{
  if (filePath == NULL || filePath[0] == '\0' || !platf::fileExists(filePath)) {
    return false;
  }
  const structs::string pathStr(filePath);
  if (stack.find(pathStr) != stack.end()) {
    return true;
  }
  json::object* root = NULL;
  json::parse_file(filePath, root);
  if (root == NULL) {
    return false;
  }
  stack.push_back(pathStr);
  bool cycle = false;
  json::array* arr = NULL;
  if ((*root)["preloads"].type() == json::value::TYPE_ARRAY) {
    arr = &(*root)["preloads"].unwrap<json::array>();
  } else if ((*root)["includes"].type() == json::value::TYPE_ARRAY) {
    arr = &(*root)["includes"].unwrap<json::array>();
  }
  char dir[512];
  parentDir(filePath, dir, (int)sizeof(dir));
  if (arr != NULL) {
    for (int i = 0; i < arr->size(); ++i) {
      if ((*arr)[i].type() != json::value::TYPE_STRING) {
        continue;
      }
      char resolved[512];
      joinPath(resolved,
               (int)sizeof(resolved),
               dir,
               (*arr)[i].unwrap<structs::string>().cstr());
      if (preloadWalkCycle(resolved, stack)) {
        cycle = true;
        break;
      }
    }
  }
  if (stack.size() > 0) {
    stack.pop_back();
  }
  mSAFE_DELETE(root);
  return cycle;
}

static void
resolve_doc_path_impl(const asset_document& doc, const char* file, char* out, int outSize)
{
  if (file != NULL && (file[0] == '/' || file[0] == '\\' ||
                       (file[0] != '\0' && file[1] == ':'))) {
    copyBounded(out, outSize, file);
    return;
  }
  char dir[512];
  if (doc.path[0] != '\0') {
    parentDir(doc.path, dir, (int)sizeof(dir));
  } else {
    copyBounded(dir, (int)sizeof(dir), doc.browseDir);
  }
  joinPath(out, outSize, dir, file);
}

static void
resolve_entry_file_impl(const asset_document& doc,
                 const char* origin,
                 const char* file,
                 char* out,
                 int outSize)
{
  if (origin != NULL && origin[0] != '\0') {
    char dir[512];
    parentDir(origin, dir, (int)sizeof(dir));
    joinPath(out, outSize, dir, file);
    if (platf::fileExists(out)) {
      return;
    }
  }
  resolve_doc_path_impl(doc, file, out, outSize);
}


static const char*
jsonStrAt(json::object& obj, const char* key)
{
  if (obj[key].type() != json::value::TYPE_STRING) {
    return "";
  }
  return obj[key].unwrap<structs::string>().cstr();
}

enum
{
  TEX_WRAP_REPEAT = 0,
  TEX_WRAP_CLAMP = 1,
  TEX_WRAP_MIRROR = 2,
  TEX_FILTER_LINEAR = 0,
  TEX_FILTER_NEAREST = 1,
  TEX_FILTER_MIPMAP = 2
};

static void
initTextureEntry(asset_texture_entry& e)
{
  memset(&e, 0, sizeof(e));
  e.nframes = 1;
  e.wrapS = TEX_WRAP_REPEAT;
  e.wrapT = TEX_WRAP_REPEAT;
  e.minFilter = TEX_FILTER_MIPMAP;
  e.magFilter = TEX_FILTER_LINEAR;
  e.crop[2] = 1.0f;
  e.crop[3] = 1.0f;
  e.tile[0] = 1.0f;
  e.tile[1] = 1.0f;
}

static int
wrapFromName(const char* name, int fallback)
{
  if (name == NULL || name[0] == '\0') {
    return fallback;
  }
  if (strcmp(name, "clamp") == 0 || strcmp(name, "clamp_to_edge") == 0) {
    return TEX_WRAP_CLAMP;
  }
  if (strcmp(name, "mirror") == 0 || strcmp(name, "mirrored_repeat") == 0) {
    return TEX_WRAP_MIRROR;
  }
  if (strcmp(name, "repeat") == 0) {
    return TEX_WRAP_REPEAT;
  }
  return fallback;
}

static int
filterFromName(const char* name, int fallback)
{
  if (name == NULL || name[0] == '\0') {
    return fallback;
  }
  if (strcmp(name, "nearest") == 0) {
    return TEX_FILTER_NEAREST;
  }
  if (strcmp(name, "linear") == 0) {
    return TEX_FILTER_LINEAR;
  }
  if (strcmp(name, "mipmap") == 0) {
    return TEX_FILTER_MIPMAP;
  }
  return fallback;
}

static const char*
wrapName(int wrap)
{
  if (wrap == TEX_WRAP_CLAMP) {
    return "clamp";
  }
  if (wrap == TEX_WRAP_MIRROR) {
    return "mirror";
  }
  return "repeat";
}

static const char*
filterName(int filter)
{
  if (filter == TEX_FILTER_NEAREST) {
    return "nearest";
  }
  if (filter == TEX_FILTER_MIPMAP) {
    return "mipmap";
  }
  return "linear";
}

static void
readFloats(json::value& val, float* out, int n)
{
  if (val.type() == json::value::TYPE_NUMBER && n > 0) {
    out[0] = (float)val.unwrap<double>();
    return;
  }
  if (val.type() != json::value::TYPE_ARRAY) {
    return;
  }
  json::array& arr = val.unwrap<json::array>();
  const int count = arr.size() < n ? arr.size() : n;
  for (int i = 0; i < count; ++i) {
    if (arr[i].type() == json::value::TYPE_NUMBER) {
      out[i] = (float)arr[i].unwrap<double>();
    }
  }
}

static void
readTextureExtras(asset_texture_entry& e, json::object& o)
{
  if (o["nframes"].type() == json::value::TYPE_NUMBER) {
    e.nframes = (int)o["nframes"].unwrap<double>();
  }
  if (o["ncols"].type() == json::value::TYPE_NUMBER) {
    e.ncols = (int)o["ncols"].unwrap<double>();
  }
  const char* wrapBoth = jsonStrAt(o, "wrap");
  e.wrapS = wrapFromName(wrapBoth, e.wrapS);
  e.wrapT = wrapFromName(wrapBoth, e.wrapT);
  e.wrapS = wrapFromName(jsonStrAt(o, "wrap_s"), e.wrapS);
  e.wrapT = wrapFromName(jsonStrAt(o, "wrap_t"), e.wrapT);
  const char* filterBoth = jsonStrAt(o, "filter");
  e.minFilter = filterFromName(filterBoth, e.minFilter);
  e.magFilter = filterFromName(filterBoth, e.magFilter);
  e.minFilter = filterFromName(jsonStrAt(o, "min_filter"), e.minFilter);
  e.magFilter = filterFromName(jsonStrAt(o, "mag_filter"), e.magFilter);
  readFloats(o["crop"], e.crop, 4);
  readFloats(o["tile"], e.tile, 2);
}

static void
writeTextureExtras(const asset_texture_entry& e, json::object& o)
{
  if (e.nframes > 1) {
    o["nframes"] = e.nframes;
  }
  if (e.ncols > 0) {
    o["ncols"] = e.ncols;
  }
  if (e.wrapS == e.wrapT) {
    if (e.wrapS != TEX_WRAP_REPEAT) {
      o["wrap"] = wrapName(e.wrapS);
    }
  } else {
    o["wrap_s"] = wrapName(e.wrapS);
    o["wrap_t"] = wrapName(e.wrapT);
  }
  if (e.minFilter == e.magFilter) {
    if (e.minFilter != TEX_FILTER_MIPMAP) {
      o["filter"] = filterName(e.minFilter);
    }
  } else {
    if (e.minFilter != TEX_FILTER_MIPMAP) {
      o["min_filter"] = filterName(e.minFilter);
    }
    if (e.magFilter != TEX_FILTER_LINEAR) {
      o["mag_filter"] = filterName(e.magFilter);
    }
  }
  if (e.crop[0] != 0.0f || e.crop[1] != 0.0f || e.crop[2] != 1.0f ||
      e.crop[3] != 1.0f) {
    json::array crop;
    crop.push(json::number((double)e.crop[0]));
    crop.push(json::number((double)e.crop[1]));
    crop.push(json::number((double)e.crop[2]));
    crop.push(json::number((double)e.crop[3]));
    o["crop"] = crop;
  }
  if (e.tile[0] != 1.0f || e.tile[1] != 1.0f) {
    json::array tile;
    tile.push(json::number((double)e.tile[0]));
    tile.push(json::number((double)e.tile[1]));
    o["tile"] = tile;
  }
}

static void
initCodeEntry(asset_shader_code_entry& e)
{
  memset(&e, 0, sizeof(e));
  copyBounded(e.type, (int)sizeof(e.type), "frag");
  e.defineCount = 0;
  e.instancedRendering = false;
}

static void
readCodeExtras(asset_shader_code_entry& e, json::object& o)
{
  e.defineCount = 0;
  e.instancedRendering = false;
  if (o["instanced_rendering"].type() == json::value::TYPE_BOOLEAN) {
    e.instancedRendering = o["instanced_rendering"].unwrap<bool>();
  } else if (o["instanced_rendering"].type() == json::value::TYPE_NUMBER) {
    e.instancedRendering = o["instanced_rendering"].unwrap<double>() > 0.0;
  }
  if (o["defines"].type() != json::value::TYPE_OBJECT) {
    return;
  }
  json::object& defs = o["defines"].unwrap<json::object>();
  for (int i = 0; i < (int)defs.map().size() &&
                  e.defineCount < ASSET_EDITOR_MAX_CODE_DEFINES;
       ++i) {
    auto kv = defs.map().keyval(i);
    asset_shader_define_entry& def = e.defines[e.defineCount++];
    copyBounded(def.key, (int)sizeof(def.key), kv.first.cstr());
    copyBounded(def.value,
                (int)sizeof(def.value),
                kv.second.as_string().cstr());
  }
}

static void
writeCodeExtras(const asset_shader_code_entry& e, json::object& o)
{
  if (e.instancedRendering) {
    o["instanced_rendering"] = true;
  }
  if (e.defineCount <= 0) {
    return;
  }
  json::object defs;
  for (int i = 0; i < e.defineCount; ++i) {
    if (e.defines[i].key[0] == '\0') {
      continue;
    }
    char* end = NULL;
    const double num = strtod(e.defines[i].value, &end);
    if (e.defines[i].value[0] != '\0' && end != NULL && *end == '\0') {
      defs[structs::string(e.defines[i].key)] = json::number(num);
    } else if (e.defines[i].value[0] != '\0') {
      defs[structs::string(e.defines[i].key)] = e.defines[i].value;
    } else {
      defs[structs::string(e.defines[i].key)] = json::number(1.0);
    }
  }
  if (defs.size() > 0) {
    o["defines"] = defs;
  }
}
static bool
textureNameExists(const asset_document& doc, const char* name)
{
  for (int i = 0; i < doc.textureCount; ++i) {
    if (strcmp(doc.textures[i].name, name) == 0) {
      return true;
    }
  }
  return false;
}

static void
initMeshEntry(asset_mesh_entry& e)
{
  memset(&e, 0, sizeof(e));
  e.fix_up_axis = true;
}

static bool
meshNameExists(const asset_document& doc, const char* name)
{
  for (int i = 0; i < doc.meshCount; ++i) {
    if (strcmp(doc.meshes[i].name, name) == 0) {
      return true;
    }
  }
  return false;
}

static bool
meshUrlExists(const asset_document& doc, const char* url)
{
  for (int i = 0; i < doc.meshCount; ++i) {
    if (strcmp(doc.meshes[i].url, url) == 0) {
      return true;
    }
  }
  return false;
}

static void
sync_mesh_entry_url_impl(asset_document& /*doc*/, asset_mesh_entry& e)
{
  if (e.name[0] == '\0') {
    e.url[0] = '\0';
    return;
  }
  char url[512];
  snprintf(url, (int)sizeof(url), "mesh/%s", e.name);
  copyBounded(e.url, (int)sizeof(e.url), url);
}

static bool
appendMeshEntry(asset_document& doc,
                const char* name,
                const char* url,
                const char* file,
                const char* origin)
{
  if (name == NULL || name[0] == '\0' || url == NULL || url[0] == '\0' ||
      doc.meshCount >= ASSET_EDITOR_MAX_MESHES || meshUrlExists(doc, url)) {
    return false;
  }
  asset_mesh_entry& e = doc.meshes[doc.meshCount++];
  initMeshEntry(e);
  copyBounded(e.name, (int)sizeof(e.name), name);
  copyBounded(e.url, (int)sizeof(e.url), url);
  if (file != NULL) {
    copyBounded(e.file, (int)sizeof(e.file), file);
  }
  if (origin != NULL) {
    copyBounded(e.origin, (int)sizeof(e.origin), origin);
  }
  return true;
}

static bool
codeNameExists(const asset_document& doc, const char* name)
{
  for (int i = 0; i < doc.codeCount; ++i) {
    if (strcmp(doc.codes[i].name, name) == 0) {
      return true;
    }
  }
  return false;
}

static bool
progNameExists(const asset_document& doc, const char* name)
{
  for (int i = 0; i < doc.progCount; ++i) {
    if (strcmp(doc.progs[i].name, name) == 0) {
      return true;
    }
  }
  return false;
}

static bool
shaderNameExists(const asset_document& doc, const char* name)
{
  for (int i = 0; i < doc.shaderCount; ++i) {
    if (strcmp(doc.shaders[i].name, name) == 0) {
      return true;
    }
  }
  return false;
}

static bool
materialNameExists(const asset_document& doc, const char* name)
{
  if (doc.materials_iface.name_exists != NULL) {
    return doc.materials_iface.name_exists(doc.materials_iface.user, name);
  }
  return false;
}

static bool
texture_is_used_catalog(const asset_document& doc, const char* name)
{
  if (name == NULL || name[0] == '\0') {
    return false;
  }
  if (doc.materials_iface.texture_is_used != NULL) {
    return doc.materials_iface.texture_is_used(doc.materials_iface.user, name);
  }
  return false;
}


static bool
codeIsUsed(const asset_document& doc, const char* name)
{
  if (name == NULL || name[0] == '\0') {
    return false;
  }
  for (int i = 0; i < doc.progCount; ++i) {
    const asset_shader_prog_entry& pr = doc.progs[i];
    if (strcmp(pr.vertcode, name) == 0 || strcmp(pr.fragRender, name) == 0 ||
        strcmp(pr.fragShadow, name) == 0 || strcmp(pr.shadowVert, name) == 0) {
      return true;
    }
  }
  return false;
}

static bool
progIsUsed(const asset_document& doc, const char* name)
{
  if (name == NULL || name[0] == '\0') {
    return false;
  }
  for (int i = 0; i < doc.shaderCount; ++i) {
    if (strcmp(doc.shaders[i].renderprog, name) == 0 ||
        strcmp(doc.shaders[i].shadowprog, name) == 0 ||
        strcmp(doc.shaders[i].skinned_renderprog, name) == 0 ||
        strcmp(doc.shaders[i].skinned_shadowprog, name) == 0) {
      return true;
    }
  }
  return false;
}

static bool
shaderIsUsed(const asset_document& doc, const char* name)
{
  if (name == NULL || name[0] == '\0') {
    return false;
  }
  if (doc.materials_iface.shader_is_used != NULL) {
    return doc.materials_iface.shader_is_used(doc.materials_iface.user, name);
  }
  return false;
}

static json::object*
drawinstConstr(json::object& drawinst)
{
  if (drawinst["*"].type() == json::value::TYPE_OBJECT) {
    return &drawinst["*"].unwrap<json::object>();
  }
  for (int i = 0; i < (int)drawinst.map().size(); ++i) {
    auto kv = drawinst.map().keyval(i);
    if (kv.second.type() == json::value::TYPE_OBJECT) {
      return &kv.second.unwrap<json::object>();
    }
  }
  return NULL;
}

static bool
mesh_ref_matches_name_impl(const asset_document& doc,
                   const char* meshName,
                   const char* ref)
{
  if (meshName == NULL || meshName[0] == '\0' || ref == NULL || ref[0] == '\0') {
    return false;
  }
  char url[512];
  snprintf(url, (int)sizeof(url), "mesh/%s", meshName);
  if (strcmp(ref, url) == 0 || strcmp(ref, meshName) == 0) {
    return true;
  }
  for (int i = 0; i < doc.meshCount; ++i) {
    if (strcmp(doc.meshes[i].name, meshName) != 0) {
      continue;
    }
    if (strcmp(ref, doc.meshes[i].url) == 0) {
      return true;
    }
    if (doc.meshes[i].file[0] != '\0') {
      char resolved[512];
      resolve_entry_file_impl(
        doc, doc.meshes[i].origin, doc.meshes[i].file, resolved, (int)sizeof(resolved));
      if (resolved[0] != '\0' && strcmp(ref, resolved) == 0) {
        return true;
      }
      if (strcmp(ref, doc.meshes[i].file) == 0) {
        return true;
      }
    }
  }
  return false;
}

static bool
jsonStringEqName(const char* jsonVal, const char* name)
{
  return name != NULL && name[0] != '\0' && jsonVal != NULL &&
         strcmp(jsonVal, name) == 0;
}

static bool
objectNodeUsesResource(const asset_document& doc,
                       int selKind,
                       const char* name,
                       json::object& node)
{
  if (name == NULL || name[0] == '\0') {
    return false;
  }

  if (selKind == ASSET_DOC_SEL_TEXTURE) {
    if (node["particle_emitter"].type() == json::value::TYPE_OBJECT) {
      json::object& pe =
        node["particle_emitter"].unwrap<json::object>();
      if (jsonStringEqName(jsonStrAt(pe, "texture"), name)) {
        return true;
      }
    }
    if (node["decal_spawner"].type() == json::value::TYPE_OBJECT) {
      json::object& ds = node["decal_spawner"].unwrap<json::object>();
      if (jsonStringEqName(jsonStrAt(ds, "texture"), name)) {
        return true;
      }
    }
    if (node["billboard"].type() == json::value::TYPE_OBJECT) {
      json::object& bb = node["billboard"].unwrap<json::object>();
      if (jsonStringEqName(jsonStrAt(bb, "texture"), name)) {
        return true;
      }
    }
  }

  if (node["drawinst"].type() != json::value::TYPE_OBJECT) {
    return false;
  }
  json::object* constr =
    drawinstConstr(node["drawinst"].unwrap<json::object>());
  if (constr == NULL) {
    return false;
  }

  if (selKind == ASSET_DOC_SEL_TEXTURE &&
      jsonStringEqName(jsonStrAt(*constr, "texture"), name)) {
    return true;
  }

  if (selKind == ASSET_DOC_SEL_MATERIAL &&
      (*constr)["materials"].type() == json::value::TYPE_ARRAY) {
    json::array& mats = (*constr)["materials"].unwrap<json::array>();
    for (int mi = 0; mi < mats.size(); ++mi) {
      if (mats[mi].type() != json::value::TYPE_STRING) {
        continue;
      }
      if (jsonStringEqName(mats[mi].unwrap<structs::string>().cstr(), name)) {
        return true;
      }
    }
  }

  if (selKind == ASSET_DOC_SEL_MESH &&
      (*constr)["type"].type() == json::value::TYPE_STRING &&
      (*constr)["type"].unwrap<structs::string>().equals_i("mesh") &&
      (*constr)["args"].type() == json::value::TYPE_ARRAY) {
    json::array& args = (*constr)["args"].unwrap<json::array>();
    if (args.size() > 0 && args[0].type() == json::value::TYPE_STRING) {
      if (mesh_ref_matches_name_impl(doc, name, args[0].unwrap<structs::string>().cstr())) {
        return true;
      }
    }
  }

  return false;
}

static bool
document_uses_resource_from_file(const asset_document& doc, int selKind, const char* name)
{
  if (doc.path[0] == '\0') {
    return false;
  }
  json::object* root = NULL;
  json::parse_file(doc.path, root);
  if (root == NULL || (*root)["objects"].type() != json::value::TYPE_ARRAY) {
    mSAFE_DELETE(root);
    return false;
  }
  json::array& objs = (*root)["objects"].unwrap<json::array>();
  for (int i = 0; i < objs.size(); ++i) {
    if (objs[i].type() != json::value::TYPE_OBJECT) {
      continue;
    }
    if (objectNodeUsesResource(
          doc, selKind, name, objs[i].unwrap<json::object>())) {
      mSAFE_DELETE(root);
      return true;
    }
  }
  mSAFE_DELETE(root);
  return false;
}

static bool
document_uses_resource_impl(const asset_document& doc, int selKind, const char* name)
{
  if (doc.hooks.uses_resource != NULL) {
    return doc.hooks.uses_resource(selKind, name, doc.hooks.user);
  }
  return document_uses_resource_from_file(doc, selKind, name);
}

static void
propagate_internal_resource_rename(asset_document& doc,
                                int selKind,
                                const char* oldName,
                                const char* newName)
{
  if (oldName == NULL || oldName[0] == '\0' || newName == NULL ||
      newName[0] == '\0' || strcmp(oldName, newName) == 0) {
    return;
  }

  if (selKind == ASSET_DOC_SEL_CODE) {
    for (int i = 0; i < doc.progCount; ++i) {
      asset_shader_prog_entry& pr = doc.progs[i];
      if (strcmp(pr.vertcode, oldName) == 0) {
        copyBounded(pr.vertcode, (int)sizeof(pr.vertcode), newName);
      }
      if (strcmp(pr.fragRender, oldName) == 0) {
        copyBounded(pr.fragRender, (int)sizeof(pr.fragRender), newName);
      }
      if (strcmp(pr.fragShadow, oldName) == 0) {
        copyBounded(pr.fragShadow, (int)sizeof(pr.fragShadow), newName);
      }
      if (strcmp(pr.shadowVert, oldName) == 0) {
        copyBounded(pr.shadowVert, (int)sizeof(pr.shadowVert), newName);
      }
    }
  } else if (selKind == ASSET_DOC_SEL_PROG) {
    for (int i = 0; i < doc.shaderCount; ++i) {
      if (strcmp(doc.shaders[i].renderprog, oldName) == 0) {
        copyBounded(
          doc.shaders[i].renderprog, (int)sizeof(doc.shaders[i].renderprog), newName);
      }
      if (strcmp(doc.shaders[i].shadowprog, oldName) == 0) {
        copyBounded(
          doc.shaders[i].shadowprog, (int)sizeof(doc.shaders[i].shadowprog), newName);
      }
      if (strcmp(doc.shaders[i].skinned_renderprog, oldName) == 0) {
        copyBounded(doc.shaders[i].skinned_renderprog,
                    (int)sizeof(doc.shaders[i].skinned_renderprog),
                    newName);
      }
      if (strcmp(doc.shaders[i].skinned_shadowprog, oldName) == 0) {
        copyBounded(doc.shaders[i].skinned_shadowprog,
                    (int)sizeof(doc.shaders[i].skinned_shadowprog),
                    newName);
      }
    }
  } else if (selKind == ASSET_DOC_SEL_MATERIAL) {
    for (int i = 0; i < doc.meshCount; ++i) {
      const data::m3d_loader::mesh_metadata* meta =
        game_instance != NULL && game_instance->assets != NULL
          ? game_instance->assets->find_mesh_m3d_metadata(doc.meshes[i].name)
          : NULL;
      for (int pi = 0; pi < ASSET_EDITOR_MAX_MESH_PARTS; ++pi) {
        char* name = doc.meshes[i].materials[pi];
        const bool byFileName = name[0] == '\0' && meta != NULL &&
                                pi < (int)meta->materials.size() &&
                                meta->materials[pi].name == oldName;
        if (byFileName || strcmp(name, oldName) == 0) {
          copyBounded(name, (int)sizeof(doc.meshes[i].materials[pi]), newName);
        }
      }
    }
  } else if (selKind == ASSET_DOC_SEL_SHADER ||
             selKind == ASSET_DOC_SEL_TEXTURE) {
    if (doc.materials_iface.propagate_resource_rename != NULL) {
      doc.materials_iface.propagate_resource_rename(
        doc.materials_iface.user, selKind, oldName, newName);
    }
  }
}

static bool
rename_resource_in_document_file(asset_document& doc,
                             int selKind,
                             const char* oldName,
                             const char* newName)
{
  if (doc.path[0] == '\0') {
    return false;
  }
  json::object* root = NULL;
  json::parse_file(doc.path, root);
  if (root == NULL || (*root)["objects"].type() != json::value::TYPE_ARRAY) {
    mSAFE_DELETE(root);
    return false;
  }
  json::array& objs = (*root)["objects"].unwrap<json::array>();
  bool changed = false;
  for (int i = 0; i < objs.size(); ++i) {
    if (objs[i].type() != json::value::TYPE_OBJECT) {
      continue;
    }
    json::object& node = objs[i].unwrap<json::object>();
    if (selKind == ASSET_DOC_SEL_TEXTURE) {
      if (node["particle_emitter"].type() == json::value::TYPE_OBJECT) {
        json::object& pe =
          node["particle_emitter"].unwrap<json::object>();
        if (jsonStringEqName(jsonStrAt(pe, "texture"), oldName)) {
          pe["texture"] = newName;
          changed = true;
        }
      }
      if (node["decal_spawner"].type() == json::value::TYPE_OBJECT) {
        json::object& ds =
          node["decal_spawner"].unwrap<json::object>();
        if (jsonStringEqName(jsonStrAt(ds, "texture"), oldName)) {
          ds["texture"] = newName;
          changed = true;
        }
      }
      if (node["billboard"].type() == json::value::TYPE_OBJECT) {
        json::object& bb = node["billboard"].unwrap<json::object>();
        if (jsonStringEqName(jsonStrAt(bb, "texture"), oldName)) {
          bb["texture"] = newName;
          changed = true;
        }
      }
    }
    if (node["drawinst"].type() == json::value::TYPE_OBJECT) {
      json::object* constr =
        drawinstConstr(node["drawinst"].unwrap<json::object>());
      if (constr != NULL) {
        if (selKind == ASSET_DOC_SEL_TEXTURE &&
            jsonStringEqName(jsonStrAt(*constr, "texture"), oldName)) {
          (*constr)["texture"] = newName;
          changed = true;
        }
        if (selKind == ASSET_DOC_SEL_MATERIAL &&
            constr->operator[]("materials").type() == json::value::TYPE_ARRAY) {
          json::array& mats =
            constr->operator[]("materials").unwrap<json::array>();
          for (int mi = 0; mi < mats.size(); ++mi) {
            if (mats[mi].type() != json::value::TYPE_STRING) {
              continue;
            }
            if (jsonStringEqName(mats[mi].unwrap<structs::string>().cstr(), oldName)) {
              mats[mi] = newName;
              changed = true;
            }
          }
        }
        if (selKind == ASSET_DOC_SEL_MESH &&
            constr->operator[]("type").type() == json::value::TYPE_STRING &&
            constr->operator[]("type").unwrap<structs::string>().equals_i("mesh") &&
            constr->operator[]("args").type() == json::value::TYPE_ARRAY) {
          json::array& args =
            constr->operator[]("args").unwrap<json::array>();
          if (args.size() > 0 && args[0].type() == json::value::TYPE_STRING) {
            const char* ref = args[0].unwrap<structs::string>().cstr();
            if (mesh_ref_matches_name_impl(doc, oldName, ref)) {
              char url[512];
              snprintf(url, (int)sizeof(url), "mesh/%s", newName);
              args[0] = url;
              changed = true;
            }
          }
        }
      }
    }
  }
  if (changed) {
    writeJsonFile(doc.path, *root);
  }
  mSAFE_DELETE(root);
  return changed;
}

static void
propagate_resource_rename_impl(asset_document& doc,
                        int selKind,
                        const char* oldName,
                        const char* newName)
{
  propagate_internal_resource_rename(doc, selKind, oldName, newName);
  if (doc.hooks.propagate_rename != NULL) {
    doc.hooks.propagate_rename(selKind, oldName, newName, doc.hooks.user);
  } else {
    rename_resource_in_document_file(doc, selKind, oldName, newName);
  }
  doc.dirty = true;
}

static bool
meshUsesMaterial(const asset_document& doc, const char* name)
{
  for (int i = 0; i < doc.meshCount; ++i) {
    for (int pi = 0; pi < ASSET_EDITOR_MAX_MESH_PARTS; ++pi) {
      if (strcmp(doc.meshes[i].materials[pi], name) == 0) {
        return true;
      }
    }
  }
  return false;
}

static bool
resource_is_used_impl(const asset_document& doc, int selKind, const char* name)
{
  if (name == NULL || name[0] == '\0') {
    return false;
  }
  switch (selKind) {
  case ASSET_DOC_SEL_TEXTURE:
    if (texture_is_used_catalog(doc, name)) {
      return true;
    }
    break;
  case ASSET_DOC_SEL_CODE:
    if (codeIsUsed(doc, name)) {
      return true;
    }
    break;
  case ASSET_DOC_SEL_PROG:
    if (progIsUsed(doc, name)) {
      return true;
    }
    break;
  case ASSET_DOC_SEL_SHADER:
    if (shaderIsUsed(doc, name)) {
      return true;
    }
    break;
  case ASSET_DOC_SEL_MATERIAL:
    if (meshUsesMaterial(doc, name)) {
      return true;
    }
    break;
  case ASSET_DOC_SEL_MESH:
    break;
  default:
    break;
  }
  return document_uses_resource_impl(doc, selKind, name);
}

static int sRenameTrackKind = ASSET_DOC_SEL_NONE;
static int sRenameTrackIndex = -1;
static char sRenamePrevName[128];

static void
track_rename_name_impl(asset_document& doc, int selKind, int selIndex, const char* name)
{
  if (selKind != sRenameTrackKind || selIndex != sRenameTrackIndex) {
    sRenameTrackKind = selKind;
    sRenameTrackIndex = selIndex;
    copyBounded(sRenamePrevName, (int)sizeof(sRenamePrevName), name);
  }
}

static void
rename_resource_impl(asset_document& doc,
                     int selKind,
                     const char* newName,
                     void (*on_mesh_renamed)(asset_document& doc))
{
  if (newName == NULL || newName[0] == '\0' ||
      strcmp(newName, sRenamePrevName) == 0) {
    return;
  }
  propagate_resource_rename_impl(doc, selKind, sRenamePrevName, newName);
  doc.pendingRenameKind = selKind;
  copyBounded(doc.pendingRenameOld, (int)sizeof(doc.pendingRenameOld), sRenamePrevName);
  copyBounded(doc.pendingRenameNew, (int)sizeof(doc.pendingRenameNew), newName);
  copyBounded(sRenamePrevName, (int)sizeof(sRenamePrevName), newName);
  if (on_mesh_renamed != NULL) {
    on_mesh_renamed(doc);
  }
}
static bool
read_from_object_impl(asset_document& doc, json::object& root)
{
  clear_catalog_impl(doc);

  json::array* preloadArr = NULL;
  if (root["preloads"].type() == json::value::TYPE_ARRAY) {
    preloadArr = &root["preloads"].unwrap<json::array>();
  } else if (root["includes"].type() == json::value::TYPE_ARRAY) {
    preloadArr = &root["includes"].unwrap<json::array>();
  }
  if (preloadArr != NULL) {
    for (int i = 0; i < preloadArr->size() &&
                    doc.preloadCount < ASSET_EDITOR_MAX_PRELOADS;
         ++i) {
      if ((*preloadArr)[i].type() != json::value::TYPE_STRING) {
        continue;
      }
      asset_preload_entry& e = doc.preloads[doc.preloadCount];
      memset(&e, 0, sizeof(e));
      copyBounded(e.path, (int)sizeof(e.path),
                  (*preloadArr)[i].unwrap<structs::string>().cstr());
      e.implicit = false;
      ++doc.preloadCount;
    }
  }

  if (root["textures"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["textures"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.textureCount < ASSET_EDITOR_MAX_TEXTURES;
         ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      asset_texture_entry& e = doc.textures[doc.textureCount];
      initTextureEntry(e);
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "file", e.file, (int)sizeof(e.file));
      readTextureExtras(e, o);
      ++doc.textureCount;
    }
  }

  if (root["meshes"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["meshes"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.meshCount < ASSET_EDITOR_MAX_MESHES; ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      asset_mesh_entry& e = doc.meshes[doc.meshCount];
      initMeshEntry(e);
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "file", e.file, (int)sizeof(e.file));
      e.fix_up_axis = true;
      if (o["fix_up_axis"].type() == data::json::value::TYPE_BOOLEAN) {
        e.fix_up_axis = o["fix_up_axis"].unwrap<bool>();
      } else if (o["fix_up_axis"].type() == data::json::value::TYPE_NUMBER) {
        e.fix_up_axis = o["fix_up_axis"].unwrap<double>() > 0.0;
      }
      if (o["materials"].type() == json::value::TYPE_ARRAY) {
        json::array& names = o["materials"].unwrap<json::array>();
        for (int pi = 0; pi < names.size() && pi < ASSET_EDITOR_MAX_MESH_PARTS;
             ++pi) {
          if (names[pi].type() == json::value::TYPE_STRING) {
            copyBounded(e.materials[pi],
                        (int)sizeof(e.materials[pi]),
                        names[pi].unwrap<structs::string>().cstr());
          }
        }
      }
      sync_mesh_entry_url_impl(doc, e);
      ++doc.meshCount;
    }
  }

  if (root["shadercodes"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["shadercodes"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.codeCount < ASSET_EDITOR_MAX_CODES; ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      asset_shader_code_entry& e = doc.codes[doc.codeCount];
      initCodeEntry(e);
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "file", e.file, (int)sizeof(e.file));
      readStringField(o, "type", e.type, (int)sizeof(e.type));
      readCodeExtras(e, o);
      ++doc.codeCount;
    }
  }

  if (root["shaderprograms"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["shaderprograms"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.progCount < ASSET_EDITOR_MAX_PROGS; ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      asset_shader_prog_entry& e = doc.progs[doc.progCount];
      memset(&e, 0, sizeof(e));
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "vertcode", e.vertcode, (int)sizeof(e.vertcode));
      readStringField(o, "shadowvertcode", e.shadowVert, (int)sizeof(e.shadowVert));
      if (o["fragcode"].type() == json::value::TYPE_OBJECT) {
        json::object& fc = o["fragcode"].unwrap<json::object>();
        readStringField(fc, "render", e.fragRender, (int)sizeof(e.fragRender));
        readStringField(fc, "shadow", e.fragShadow, (int)sizeof(e.fragShadow));
      } else {
        readStringField(o, "fragcode", e.fragRender, (int)sizeof(e.fragRender));
      }
      ++doc.progCount;
    }
  }

  if (root["shaders"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["shaders"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.shaderCount < ASSET_EDITOR_MAX_SHADERS;
         ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      asset_shader_entry& e = doc.shaders[doc.shaderCount];
      memset(&e, 0, sizeof(e));
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "renderprog", e.renderprog, (int)sizeof(e.renderprog));
      readStringField(o, "shadowprog", e.shadowprog, (int)sizeof(e.shadowprog));
      readStringField(o,
                      "skinned_renderprog",
                      e.skinned_renderprog,
                      (int)sizeof(e.skinned_renderprog));
      readStringField(o,
                      "skinned_shadowprog",
                      e.skinned_shadowprog,
                      (int)sizeof(e.skinned_shadowprog));
      e.internal = e.name[0] == '_' && e.name[1] == '_';
      if (o["internal"].type() == json::value::TYPE_NUMBER) {
        e.internal = o["internal"].unwrap<double>() > 0.0;
      } else if (o["internal"].type() == json::value::TYPE_BOOLEAN) {
        e.internal = o["internal"].unwrap<bool>();
      }
      ++doc.shaderCount;
    }
  }

  read_materials_from_object(doc, root);
  doc.dirty = false;
  return true;
}

static void
ingest_object(asset_document& doc, json::object& root, const char* origin)
{
  if (root["textures"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["textures"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.textureCount < ASSET_EDITOR_MAX_TEXTURES;
         ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      const char* name = jsonStrAt(o, "name");
      if (name[0] == '\0' || textureNameExists(doc, name)) {
        continue;
      }
      asset_texture_entry& e = doc.textures[doc.textureCount];
      initTextureEntry(e);
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "file", e.file, (int)sizeof(e.file));
      copyBounded(e.origin, (int)sizeof(e.origin), origin);
      readTextureExtras(e, o);
      ++doc.textureCount;
    }
  }

  if (root["shadercodes"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["shadercodes"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.codeCount < ASSET_EDITOR_MAX_CODES; ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      const char* name = jsonStrAt(o, "name");
      if (name[0] == '\0' || codeNameExists(doc, name)) {
        continue;
      }
      asset_shader_code_entry& e = doc.codes[doc.codeCount];
      initCodeEntry(e);
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "file", e.file, (int)sizeof(e.file));
      readStringField(o, "type", e.type, (int)sizeof(e.type));
      readCodeExtras(e, o);
      copyBounded(e.origin, (int)sizeof(e.origin), origin);
      ++doc.codeCount;
    }
  }

  if (root["shaderprograms"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["shaderprograms"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.progCount < ASSET_EDITOR_MAX_PROGS; ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      const char* name = jsonStrAt(o, "name");
      if (name[0] == '\0' || progNameExists(doc, name)) {
        continue;
      }
      asset_shader_prog_entry& e = doc.progs[doc.progCount];
      memset(&e, 0, sizeof(e));
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "vertcode", e.vertcode, (int)sizeof(e.vertcode));
      readStringField(o, "shadowvertcode", e.shadowVert, (int)sizeof(e.shadowVert));
      if (o["fragcode"].type() == json::value::TYPE_OBJECT) {
        json::object& fc = o["fragcode"].unwrap<json::object>();
        readStringField(fc, "render", e.fragRender, (int)sizeof(e.fragRender));
        readStringField(fc, "shadow", e.fragShadow, (int)sizeof(e.fragShadow));
      } else {
        readStringField(o, "fragcode", e.fragRender, (int)sizeof(e.fragRender));
      }
      copyBounded(e.origin, (int)sizeof(e.origin), origin);
      ++doc.progCount;
    }
  }

  if (root["shaders"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["shaders"].unwrap<json::array>();
    for (int i = 0; i < arr.size() && doc.shaderCount < ASSET_EDITOR_MAX_SHADERS;
         ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      const char* name = jsonStrAt(o, "name");
      if (name[0] == '\0' || shaderNameExists(doc, name)) {
        continue;
      }
      asset_shader_entry& e = doc.shaders[doc.shaderCount];
      memset(&e, 0, sizeof(e));
      readStringField(o, "name", e.name, (int)sizeof(e.name));
      readStringField(o, "renderprog", e.renderprog, (int)sizeof(e.renderprog));
      readStringField(o, "shadowprog", e.shadowprog, (int)sizeof(e.shadowprog));
      readStringField(o,
                      "skinned_renderprog",
                      e.skinned_renderprog,
                      (int)sizeof(e.skinned_renderprog));
      readStringField(o,
                      "skinned_shadowprog",
                      e.skinned_shadowprog,
                      (int)sizeof(e.skinned_shadowprog));
      copyBounded(e.origin, (int)sizeof(e.origin), origin);
      e.internal = e.name[0] == '_' && e.name[1] == '_';
      if (o["internal"].type() == json::value::TYPE_NUMBER) {
        e.internal = o["internal"].unwrap<double>() > 0.0;
      } else if (o["internal"].type() == json::value::TYPE_BOOLEAN) {
        e.internal = o["internal"].unwrap<bool>();
      }
      ++doc.shaderCount;
    }
  }

  if (root["materials"].type() == json::value::TYPE_ARRAY) {
    json::array& arr = root["materials"].unwrap<json::array>();
    for (int i = 0; i < arr.size(); ++i) {
      if (arr[i].type() != json::value::TYPE_OBJECT) {
        continue;
      }
      json::object& o = arr[i].unwrap<json::object>();
      char name[128];
      name[0] = '\0';
      readStringField(o, "name", name, (int)sizeof(name));
      if (!materialNameExists(doc, name)) {
        append_material_from_object(doc, o, origin);
      }
    }
  }
}

static void
write_to_object_impl(const asset_document& doc, json::object& root)
{
  {
    int nExplicit = 0;
    for (int i = 0; i < doc.preloadCount; ++i) {
      if (!doc.preloads[i].implicit) {
        ++nExplicit;
      }
    }
    if (nExplicit > 0) {
      root["preloads"] = json::array();
      json::array& arr = root["preloads"].unwrap<json::array>();
      for (int i = 0; i < doc.preloadCount; ++i) {
        if (!doc.preloads[i].implicit) {
          char stored[512];
          path_to_stored_impl(&doc,
                           doc.path,
                           doc.browseDir,
                           NULL,
                           doc.preloads[i].path,
                           stored,
                           (int)sizeof(stored));
          arr.push(stored);
        }
      }
    }
  }

  if (doc.textureCount > 0) {
    root["textures"] = json::array();
    json::array& arr = root["textures"].unwrap<json::array>();
    for (int i = 0; i < doc.textureCount; ++i) {
      if (doc.textures[i].origin[0] != '\0') {
        continue;
      }
      json::object o;
      o["name"] = doc.textures[i].name;
      char stored[512];
      path_to_stored_impl(&doc,
                       doc.path,
                       doc.browseDir,
                       doc.textures[i].origin,
                       doc.textures[i].file,
                       stored,
                       (int)sizeof(stored));
      o["file"] = stored;
      writeTextureExtras(doc.textures[i], o);
      arr.push(o);
    }
    if (arr.size() == 0) {
      root.map().remove("textures");
    }
  }

  if (doc.meshCount > 0) {
    root["meshes"] = json::array();
    json::array& arr = root["meshes"].unwrap<json::array>();
    for (int i = 0; i < doc.meshCount; ++i) {
      if (doc.meshes[i].origin[0] != '\0' || doc.meshes[i].file[0] == '\0') {
        continue;
      }
      json::object o;
      o["name"] = doc.meshes[i].name;
      char stored[512];
      path_to_stored_impl(&doc,
                       doc.path,
                       doc.browseDir,
                       doc.meshes[i].origin,
                       doc.meshes[i].file,
                       stored,
                       (int)sizeof(stored));
      o["file"] = stored;
      if (doc.meshes[i].fix_up_axis) {
        o["fix_up_axis"] = data::json::value(true);
      }
      int numParts = ASSET_EDITOR_MAX_MESH_PARTS;
      while (numParts > 0 && doc.meshes[i].materials[numParts - 1][0] == '\0') {
        --numParts;
      }
      if (numParts > 0) {
        json::array names;
        for (int pi = 0; pi < numParts; ++pi) {
          names.push(doc.meshes[i].materials[pi]);
        }
        o["materials"] = names;
      }
      arr.push(o);
    }
    if (arr.size() == 0) {
      root.map().remove("meshes");
    }
  }

  if (doc.codeCount > 0) {
    root["shadercodes"] = json::array();
    json::array& arr = root["shadercodes"].unwrap<json::array>();
    for (int i = 0; i < doc.codeCount; ++i) {
      if (doc.codes[i].origin[0] != '\0') {
        continue;
      }
      json::object o;
      o["name"] = doc.codes[i].name;
      char stored[512];
      path_to_stored_impl(&doc,
                       doc.path,
                       doc.browseDir,
                       doc.codes[i].origin,
                       doc.codes[i].file,
                       stored,
                       (int)sizeof(stored));
      o["file"] = stored;
      o["type"] = doc.codes[i].type;
      writeCodeExtras(doc.codes[i], o);
      arr.push(o);
    }
    if (arr.size() == 0) {
      root.map().remove("shadercodes");
    }
  }

  if (doc.progCount > 0) {
    root["shaderprograms"] = json::array();
    json::array& arr = root["shaderprograms"].unwrap<json::array>();
    for (int i = 0; i < doc.progCount; ++i) {
      if (doc.progs[i].origin[0] != '\0') {
        continue;
      }
      json::object o;
      o["name"] = doc.progs[i].name;
      o["vertcode"] = doc.progs[i].vertcode;
      if (doc.progs[i].shadowVert[0] != '\0') {
        o["shadowvertcode"] = doc.progs[i].shadowVert;
      }
      json::object frag;
      frag["render"] = doc.progs[i].fragRender;
      if (doc.progs[i].fragShadow[0] != '\0') {
        frag["shadow"] = doc.progs[i].fragShadow;
      }
      o["fragcode"] = frag;
      arr.push(o);
    }
    if (arr.size() == 0) {
      root.map().remove("shaderprograms");
    }
  }

  if (doc.shaderCount > 0) {
    root["shaders"] = json::array();
    json::array& arr = root["shaders"].unwrap<json::array>();
    for (int i = 0; i < doc.shaderCount; ++i) {
      if (doc.shaders[i].origin[0] != '\0') {
        continue;
      }
      json::object o;
      o["name"] = doc.shaders[i].name;
      o["renderprog"] = doc.shaders[i].renderprog;
      if (doc.shaders[i].shadowprog[0] != '\0') {
        o["shadowprog"] = doc.shaders[i].shadowprog;
      }
      if (doc.shaders[i].skinned_renderprog[0] != '\0') {
        o["skinned_renderprog"] = doc.shaders[i].skinned_renderprog;
      }
      if (doc.shaders[i].skinned_shadowprog[0] != '\0') {
        o["skinned_shadowprog"] = doc.shaders[i].skinned_shadowprog;
      }
      o["internal"] = doc.shaders[i].internal ? 1 : 0;
      arr.push(o);
    }
    if (arr.size() == 0) {
      root.map().remove("shaders");
    }
  }

  write_materials_to_object(doc, root);
}
static bool
has_preload_impl(const asset_document& doc, const char* path)
{
  if (path == NULL) {
    return false;
  }
  for (int i = 0; i < doc.preloadCount; ++i) {
    if (pathEq(doc.preloads[i].path, path) ||
        pathEq(fileLabel(doc.preloads[i].path), fileLabel(path))) {
      return true;
    }
  }
  return false;
}

static bool
preload_would_cycle_impl(const asset_document& doc, const char* path)
{
  structs::list<structs::string> stack;
  if (doc.path[0] != '\0') {
    stack.push_back(structs::string(doc.path));
  }
  return preloadWalkCycle(path, stack);
}

static bool
add_preload_impl(asset_document& doc, const char* path)
{
  if (path == NULL || path[0] == '\0' ||
      doc.preloadCount >= ASSET_EDITOR_MAX_PRELOADS) {
    return false;
  }
  if (has_preload_impl(doc, path)) {
    return false;
  }
  if (preload_would_cycle_impl(doc, path)) {
    return false;
  }
  asset_preload_entry& e = doc.preloads[doc.preloadCount];
  memset(&e, 0, sizeof(e));
  copyBounded(e.path, (int)sizeof(e.path), path);
  e.implicit = false;
  ++doc.preloadCount;
  refresh_imported(doc);
  doc.dirty = true;
  return true;
}
static void
refresh_imports_impl(asset_document& doc)
{
  drop_self_implicit_preloads(doc);
  refresh_imported(doc);
}
static bool
load_file_impl(asset_document& doc, const char* path)
{
  if (path == NULL || path[0] == '\0' || !platf::fileExists(path)) {
    return false;
  }
  json::object* root = NULL;
  json::parse_file(path, root);
  if (root == NULL) {
    return false;
  }
  read_from_object_impl(doc, *root);
  mSAFE_DELETE(root);
  copyBounded(doc.path, (int)sizeof(doc.path), path);
  sync_material_doc_path_impl(doc); normalize_stored_paths_impl(doc);
  refresh_imports_impl(doc);
  return true;
}

static bool
save_file_impl(asset_document& doc, const char* path)
{
  if (path == NULL || path[0] == '\0') {
    return false;
  }
  copyBounded(doc.path, (int)sizeof(doc.path), path);
  sync_material_doc_path_impl(doc); normalize_stored_paths_impl(doc);
  json::object root;
  json::object* existing = NULL;
  if (platf::fileExists(path)) {
    json::parse_file(path, existing);
  }
  if (existing != NULL) {
    if ((*existing)["objects"].type() != json::value::TYPE_NIL) {
      root["objects"] = (*existing)["objects"];
    }
    if ((*existing)["links"].type() != json::value::TYPE_NIL) {
      root["links"] = (*existing)["links"];
    }
    if ((*existing)["visibility_graph"].type() != json::value::TYPE_NIL) {
      root["visibility_graph"] = (*existing)["visibility_graph"];
    }
  }
  write_to_object_impl(doc, root);
  mSAFE_DELETE(existing);
  if (!writeJsonFile(path, root)) {
    return false;
  }
  copyBounded(doc.path, (int)sizeof(doc.path), path);
  doc.dirty = false;
  return true;
}







static void
clear_catalog_impl(asset_document& doc)
{
  char dir[512];
  copyBounded(dir, (int)sizeof(dir), doc.browseDir);
  doc.textureCount = 0;
  doc.meshCount = 0;
  doc.codeCount = 0;
  doc.progCount = 0;
  doc.shaderCount = 0;
  doc.preloadCount = 0;
  copyBounded(doc.browseDir, (int)sizeof(doc.browseDir), dir);
  append_bootstrap_preloads(doc);
  doc.dirty = false;
}


static void
read_materials_from_object(asset_document& doc, json::object& root)
{
  if (doc.materials_iface.read_from_object != NULL) {
    doc.materials_iface.read_from_object(doc.materials_iface.user, root);
  }
}

static void
write_materials_to_object(const asset_document& doc, json::object& root)
{
  if (doc.materials_iface.write_to_object != NULL) {
    doc.materials_iface.write_to_object(doc.materials_iface.user, root);
  }
}

static void
append_material_from_object(asset_document& doc,
                            json::object& o,
                            const char* origin)
{
  if (doc.materials_iface.append_from_object != NULL) {
    doc.materials_iface.append_from_object(doc.materials_iface.user, o, origin);
  }
}

static void
remove_material_at(asset_document& doc, int index)
{
  (void)doc;
  (void)index;
}


static int s_rename_track_kind = ASSET_DOC_SEL_NONE;
static int s_rename_track_index = -1;
static char s_rename_prev_name[128];

static void
ingest_file_recursive(asset_document& doc,
                    const char* path,
                    structs::list<structs::string>& visited)
{
  if (path == NULL || path[0] == '\0' || !platf::fileExists(path)) {
    return;
  }
  const structs::string pathStr(path);
  if (visited.find(pathStr) != visited.end()) {
    return;
  }
  visited.push_back(pathStr);

  json::object* root = NULL;
  json::parse_file(path, root);
  if (root == NULL) {
    return;
  }

  ingest_object(doc, *root, path);

  json::array* arr = NULL;
  if ((*root)["preloads"].type() == json::value::TYPE_ARRAY) {
    arr = &(*root)["preloads"].unwrap<json::array>();
  } else if ((*root)["includes"].type() == json::value::TYPE_ARRAY) {
    arr = &(*root)["includes"].unwrap<json::array>();
  }
  char dir[512];
  parentDir(path, dir, (int)sizeof(dir));
  if (arr != NULL) {
    for (int i = 0; i < arr->size(); ++i) {
      if ((*arr)[i].type() != json::value::TYPE_STRING) {
        continue;
      }
      char resolved[512];
      joinPath(resolved,
               (int)sizeof(resolved),
               dir,
               (*arr)[i].unwrap<structs::string>().cstr());
      ingest_file_recursive(doc, resolved, visited);
    }
  }
  mSAFE_DELETE(root);
}

static void
strip_imported(asset_document& doc)
{
  int w = 0;
  for (int i = 0; i < doc.textureCount; ++i) {
    if (doc.textures[i].origin[0] == '\0') {
      if (w != i) {
        doc.textures[w] = doc.textures[i];
      }
      ++w;
    }
  }
  doc.textureCount = w;
  w = 0;
  for (int i = 0; i < doc.meshCount; ++i) {
    if (doc.meshes[i].origin[0] == '\0') {
      if (w != i) {
        doc.meshes[w] = doc.meshes[i];
      }
      ++w;
    }
  }
  doc.meshCount = w;
  w = 0;
  for (int i = 0; i < doc.codeCount; ++i) {
    if (doc.codes[i].origin[0] == '\0') {
      if (w != i) {
        doc.codes[w] = doc.codes[i];
      }
      ++w;
    }
  }
  doc.codeCount = w;
  w = 0;
  for (int i = 0; i < doc.progCount; ++i) {
    if (doc.progs[i].origin[0] == '\0') {
      if (w != i) {
        doc.progs[w] = doc.progs[i];
      }
      ++w;
    }
  }
  doc.progCount = w;
  w = 0;
  for (int i = 0; i < doc.shaderCount; ++i) {
    if (doc.shaders[i].origin[0] == '\0') {
      if (w != i) {
        doc.shaders[w] = doc.shaders[i];
      }
      ++w;
    }
  }
  doc.shaderCount = w;
  if (doc.materials_iface.strip_imported != NULL) {
    doc.materials_iface.strip_imported(doc.materials_iface.user);
  }
}

static void
refresh_imported(asset_document& doc)
{
  strip_imported(doc);
  structs::list<structs::string> visited;
  if (doc.path[0] != '\0') {
    visited.push_back(structs::string(doc.path));
  }
  for (int i = 0; i < doc.preloadCount; ++i) {
    char resolved[512];
    resolve_doc_path_impl(doc, doc.preloads[i].path, resolved, (int)sizeof(resolved));
    ingest_file_recursive(
      doc, platf::fileExists(resolved) ? resolved : doc.preloads[i].path, visited);
  }
}

static void
append_implicit_preload(asset_document& doc, const char* path)
{
  if (path == NULL || path[0] == '\0' ||
      doc.preloadCount >= ASSET_EDITOR_MAX_PRELOADS) {
    return;
  }
  if (!platf::fileExists(path)) {
    return;
  }
  if (doc.path[0] != '\0' && pathEq(doc.path, path)) {
    return;
  }
  if (has_preload_impl(doc, path)) {
    return;
  }
  asset_preload_entry& e = doc.preloads[doc.preloadCount];
  memset(&e, 0, sizeof(e));
  copyBounded(e.path, (int)sizeof(e.path), path);
  e.implicit = true;
  ++doc.preloadCount;
}

static void
drop_self_implicit_preloads(asset_document& doc)
{
  if (doc.path[0] == '\0') {
    return;
  }
  int w = 0;
  for (int i = 0; i < doc.preloadCount; ++i) {
    if (doc.preloads[i].implicit && pathEq(doc.preloads[i].path, doc.path)) {
      continue;
    }
    if (w != i) {
      doc.preloads[w] = doc.preloads[i];
    }
    ++w;
  }
  doc.preloadCount = w;
}

static void
append_bootstrap_preloads(asset_document& doc)
{
  if (global_settings == NULL) {
    return;
  }
  char resolved[512];
  joinPath(resolved,
           (int)sizeof(resolved),
           global_settings->data_dir.cstr(),
           "engine_bootstrap_assets.json");
  append_implicit_preload(doc, resolved);
  const structs::string& bootstrap = global_settings->bootstrap_assets;
  if (bootstrap != NULL_STR && bootstrap.getLength() > 0) {
    if (platf::fileExists(bootstrap.cstr())) {
      append_implicit_preload(doc, bootstrap.cstr());
    } else {
      joinPath(resolved,
               (int)sizeof(resolved),
               global_settings->data_dir.cstr(),
               bootstrap.cstr());
      append_implicit_preload(doc, resolved);
    }
  }
}

static void
append_runtime_data_dir(const asset_document& doc, data::asset_load_args& largs)
{
  if (doc.browseDir[0] != '\0') {
    largs.data_dirs.push_back(structs::string(doc.browseDir));
  }
  if (doc.path[0] != '\0') {
    char ogDir[512];
    parentDir(doc.path, ogDir, (int)sizeof(ogDir));
    if (ogDir[0] != '\0') {
      largs.data_dirs.push_back(structs::string(ogDir));
    }
  }
}

static void
apply_runtime_assets_impl(asset_document& doc)
{
  if (game_instance == NULL || game_instance->assets == NULL) {
    return;
  }

  json::object root;
  write_to_object_impl(doc, root);
  root.map().remove("preloads");

  data::asset_load_args largs;
  largs.store = game_instance->assets;
  largs.is_reload = true;
  if (doc.path[0] != '\0') {
    largs.parent_filename = doc.path;
  } else if (doc.browseDir[0] != '\0') {
    largs.parent_filename = doc.browseDir;
  }
  append_runtime_data_dir(doc, largs);

  structs::list<structs::string> circ;
  if (doc.path[0] != '\0') {
    circ.push_back(structs::string(doc.path));
  }
  data::load_assets_object(root, largs.parent_filename, circ, largs, true);
}


} // namespace

void
asset_document::init(const char* browseDir)
{
  memset(this, 0, sizeof(*this));
  copyBounded(this->browseDir, (int)sizeof(this->browseDir), browseDir);
  append_bootstrap_preloads(*this);
  refresh_imported(*this);
}

void
asset_document::clear_catalog()
{
  char dir[512];
  copyBounded(dir, (int)sizeof(dir), browseDir);
  int pc = preloadCount;
  asset_preload_entry saved[ASSET_EDITOR_MAX_PRELOADS];
  memcpy(saved, preloads, sizeof(saved));
  memset(preloads, 0, sizeof(preloads));
  preloadCount = 0;
  textureCount = 0;
  meshCount = 0;
  codeCount = 0;
  progCount = 0;
  shaderCount = 0;
  copyBounded(browseDir, (int)sizeof(browseDir), dir);
  append_bootstrap_preloads(*this);
  dirty = false;
}

void
asset_document::sync_doc_path()
{
  sync_material_doc_path_impl(*this);
  normalize_stored_paths_impl(*this);
}

void
asset_document::to_stored_path(const char* origin,
                               const char* inPath,
                               char* out,
                               int outSize) const
{
  path_to_stored_impl(this, path, browseDir, origin, inPath, out, outSize);
}

void
asset_document::path_to_stored(const char* docPath,
                               const char* browseDir,
                               const char* origin,
                               const char* inPath,
                               char* out,
                               int outSize)
{
  path_to_stored_impl(NULL, docPath, browseDir, origin, inPath, out, outSize);
}

void
asset_document::format_resource_label(const char* name,
                                        const char* origin,
                                        const char* storedPath,
                                        char* out,
                                        int outSize) const
{
  format_resource_label_impl(*this, name, origin, storedPath, out, outSize);
}

bool
asset_document::mesh_ref_matches_name(const char* meshName, const char* ref) const
{
  return mesh_ref_matches_name_impl(*this, meshName, ref);
}

bool
asset_document::resource_is_used(int selKind, const char* name) const
{
  return resource_is_used_impl(*this, selKind, name);
}

void
asset_document::track_rename_name(int selKind, int selIndex, const char* name)
{
  track_rename_name_impl(*this, selKind, selIndex, name);
}

void
asset_document::rename_resource(int selKind,
                                const char* newName,
                                void (*on_mesh_renamed)(asset_document& doc))
{
  rename_resource_impl(*this, selKind, newName, on_mesh_renamed);
}

void
asset_document::resolve_entry_file(const char* origin,
                                   const char* file,
                                   char* out,
                                   int outSize) const
{
  resolve_entry_file_impl(*this, origin, file, out, outSize);
}

void
asset_document::resolve_doc_path(const char* file, char* out, int outSize) const
{
  resolve_doc_path_impl(*this, file, out, outSize);
}

bool
asset_document::has_doc_path() const
{
  return path[0] != '\0';
}

void
asset_document::sync_mesh_entry_url(asset_mesh_entry& e)
{
  sync_mesh_entry_url_impl(*this, e);
}

void
asset_document::apply_runtime()
{
  apply_runtime_assets_impl(*this);
  if (pendingRenameKind != ASSET_DOC_SEL_NONE) {
    if (hooks.after_rename_apply != NULL) {
      hooks.after_rename_apply(
        pendingRenameKind, pendingRenameOld, pendingRenameNew, hooks.user);
    }
    pendingRenameKind = ASSET_DOC_SEL_NONE;
    pendingRenameOld[0] = '\0';
    pendingRenameNew[0] = '\0';
  }
}

bool
asset_document::read_from_object(json::object& root)
{
  return read_from_object_impl(*this, root);
}

void
asset_document::write_to_object(json::object& root) const
{
  write_to_object_impl(*this, root);
}

bool
asset_document::load_file(const char* loadPath)
{
  return load_file_impl(*this, loadPath);
}

bool
asset_document::save_file(const char* savePath)
{
  return save_file_impl(*this, savePath);
}

void
asset_document::refresh_imports()
{
  refresh_imports_impl(*this);
}

bool
asset_document::add_preload(const char* preloadPath)
{
  return add_preload_impl(*this, preloadPath);
}

bool
asset_document::has_preload(const char* preloadPath) const
{
  return has_preload_impl(*this, preloadPath);
}

bool
asset_document::preload_would_cycle(const char* preloadPath) const
{
  return preload_would_cycle_impl(*this, preloadPath);
}

} // namespace data
