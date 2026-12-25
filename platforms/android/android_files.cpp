#include "./android_files.h"

#include <android/asset_manager.h>
#include <android/log.h>

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

extern "C"
{
FILE* __real_fopen(const char* path, const char* mode);
int __real_stat(const char* path, struct stat* out);
int __real_access(const char* path, int mode);
DIR* __real_opendir(const char* path);
struct dirent* __real_readdir(DIR* dir);
int __real_closedir(DIR* dir);
}

namespace {

AAssetManager* s_assets = NULL;
std::unordered_map<std::string, long long> s_files;             // the package's, and their sizes
std::unordered_map<std::string, std::set<std::string>> s_dirs; // and what is in each folder
std::string s_test;                                             // the folder of the test's files, or empty

// as the package has it: no "./", "//", "a/../" or "/" at the end
std::string
plain(const char* path)
{
  std::vector<std::string> parts;
  for (const char* p = path; *p != '\0';) {
    const char* end = strchr(p, '/');
    const std::string part = end != NULL ? std::string(p, end - p) : std::string(p);
    if (part == ".." && !parts.empty() && parts.back() != "..") {
      parts.pop_back();
    } else if (!part.empty() && part != ".") {
      parts.push_back(part);
    }
    p = end != NULL ? end + 1 : p + part.size();
  }
  std::string whole;
  for (const std::string& part : parts) {
    whole += (whole.empty() ? "" : "/") + part;
  }
  return whole;
}

int
asset_read(void* asset, char* to, int size)
{
  return AAsset_read((AAsset*)asset, to, (size_t)size);
}

fpos_t
asset_seek(void* asset, fpos_t offset, int whence)
{
  return (fpos_t)AAsset_seek64((AAsset*)asset, (off64_t)offset, whence);
}

int
asset_close(void* asset)
{
  AAsset_close((AAsset*)asset);
  return 0;
}

void
make_folders_of(const char* path)
{
  std::string p = path;
  for (size_t at = p.find('/', 1); at != std::string::npos; at = p.find('/', at + 1)) {
    mkdir(p.substr(0, at).c_str(), 0755);
  }
}

void
read_test_folder(const char* folder)
{
  struct stat s;
  if (folder == NULL || __real_stat(folder, &s) != 0) {
    return;
  }
  s_test = std::string(folder) + "/";
  if (FILE* f = __real_fopen((s_test + "env.txt").c_str(), "r")) {
    char line[512];
    while (fgets(line, sizeof(line), f) != NULL) {
      line[strcspn(line, "\r\n")] = '\0';
      if (char* value = strchr(line, '=')) {
        *value = '\0';
        setenv(line, value + 1, 1);
      }
    }
    fclose(f);
  }
  __android_log_print(ANDROID_LOG_INFO, "rastodon", "Test files: %s", folder);
}

// a folder: what is in the program's own and in the package's
struct both_dirs
{
  DIR* own;
  std::vector<std::string> names; // the package's
  size_t next;
  std::set<std::string> told;
  struct dirent entry;
};

} // namespace

void
android_files_init(AAssetManager* assets, const char* own_folder, const char* test_folder)
{
  s_assets = assets;
  read_test_folder(test_folder);
  if (own_folder != NULL) {
    mkdir(own_folder, 0755);
    chdir(own_folder);
  }
  AAsset* list = AAssetManager_open(assets, "files.txt", AASSET_MODE_BUFFER);
  if (list == NULL) {
    __android_log_print(ANDROID_LOG_WARN, "rastodon", "The package has no files.txt");
    return;
  }
  const std::string text((const char*)AAsset_getBuffer(list), (size_t)AAsset_getLength64(list));
  AAsset_close(list);
  for (size_t at = 0; at < text.size();) {
    const size_t end = text.find('\n', at) != std::string::npos ? text.find('\n', at) : text.size();
    const std::string line = text.substr(at, end - at);
    at = end + 1;
    const size_t space = line.find(' ');
    if (space == std::string::npos) {
      continue;
    }
    const std::string path = line.substr(space + 1);
    s_files[path] = atoll(line.c_str());
    // (it, and each folder on the way to it, in the one it is in)
    for (std::string p = path; !p.empty();) {
      const size_t slash = p.rfind('/');
      const std::string folder = slash != std::string::npos ? p.substr(0, slash) : "";
      if (!s_dirs[folder].insert(slash != std::string::npos ? p.substr(slash + 1) : p).second) {
        break;
      }
      p = folder;
    }
  }
  __android_log_print(ANDROID_LOG_INFO, "rastodon", "%d files in the package", (int)s_files.size());
}

extern "C"
{

FILE*
__wrap_fopen(const char* path, const char* mode)
{
  if (!s_test.empty() && path != NULL && path[0] != '/' && mode[0] == 'r') {
    if (FILE* test = __real_fopen((s_test + plain(path)).c_str(), mode)) {
      return test;
    }
  }
  FILE* own = __real_fopen(path, mode);
  if (own != NULL || path == NULL || path[0] == '/') {
    return own;
  }
  if (mode[0] != 'r') { // (a save, in a folder that is not there yet)
    make_folders_of(path);
    return __real_fopen(path, mode);
  }
  const std::string name = plain(path);
  if (strchr(mode, '+') != NULL || s_files.find(name) == s_files.end()) {
    errno = ENOENT;
    return NULL;
  }
  AAsset* asset = AAssetManager_open(s_assets, name.c_str(), AASSET_MODE_RANDOM);
  if (asset == NULL) {
    errno = ENOENT;
    return NULL;
  }
  FILE* file = funopen(asset, asset_read, NULL, asset_seek, asset_close);
  if (file == NULL) {
    AAsset_close(asset);
  }
  return file;
}

int
__wrap_stat(const char* path, struct stat* out)
{
  if (!s_test.empty() && path != NULL && path[0] != '/' && __real_stat((s_test + plain(path)).c_str(), out) == 0) {
    return 0;
  }
  const int own = __real_stat(path, out);
  if (own == 0 || path == NULL || path[0] == '/') {
    return own;
  }
  const std::string name = plain(path);
  const auto file = s_files.find(name);
  const bool folder = file == s_files.end() && s_dirs.find(name) != s_dirs.end();
  if (file == s_files.end() && !folder) {
    errno = ENOENT;
    return -1;
  }
  memset(out, 0, sizeof(*out));
  out->st_mode = folder ? (S_IFDIR | 0555) : (S_IFREG | 0444);
  out->st_size = folder ? 0 : (off_t)file->second;
  return 0;
}

int
__wrap_access(const char* path, int mode)
{
  struct stat s;
  if (__real_access(path, mode) == 0) {
    return 0;
  }
  return (mode & W_OK) == 0 ? __wrap_stat(path, &s) : -1;
}

DIR*
__wrap_opendir(const char* path)
{
  DIR* own = __real_opendir(path);
  const auto packed = path != NULL && path[0] != '/' ? s_dirs.find(plain(path)) : s_dirs.end();
  if (own == NULL && packed == s_dirs.end()) {
    return NULL;
  }
  both_dirs* dir = new both_dirs();
  dir->own = own;
  if (packed != s_dirs.end()) {
    dir->names.assign(packed->second.begin(), packed->second.end());
  }
  return (DIR*)dir;
}

struct dirent*
__wrap_readdir(DIR* handle)
{
  both_dirs* dir = (both_dirs*)handle;
  if (dir->own != NULL) {
    if (struct dirent* e = __real_readdir(dir->own)) {
      dir->told.insert(e->d_name);
      return e;
    }
  }
  while (dir->next < dir->names.size()) {
    const std::string& name = dir->names[dir->next++];
    if (dir->told.count(name) == 0) {
      memset(&dir->entry, 0, sizeof(dir->entry));
      strncpy(dir->entry.d_name, name.c_str(), sizeof(dir->entry.d_name) - 1);
      return &dir->entry;
    }
  }
  return NULL;
}

int
__wrap_closedir(DIR* handle)
{
  both_dirs* dir = (both_dirs*)handle;
  const int own = dir->own != NULL ? __real_closedir(dir->own) : 0;
  delete dir;
  return own;
}

} // extern "C"
