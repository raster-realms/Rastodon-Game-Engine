#include <iostream>
#include <stdarg.h> //for variable length args
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <engine/rend/device.h>

#include <engine/platf.h>
#include <engine/platf/packed_files.h>
#include "./platfdef.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#else
#include <android/log.h>
#include <time.h>
#endif

#include <GL/glew.h>

// OUTPUT
void
platf::log(const char* message, platf::log_type messtype)
{
#ifdef __EMSCRIPTEN__
  printf("%s\n", message);
#else
  __android_log_write(messtype == platf::log_type::FATAL ? ANDROID_LOG_ERROR : ANDROID_LOG_INFO, "rastodon", message);
#endif
}

bool
platf::set_log_file(const char* path)
{
  return path == NULL || path[0] == '\0';
}

// TIMMING
unsigned int
platf::get_ticks()
{
#ifdef __EMSCRIPTEN__
  return emscripten_get_now();
#else
  timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  return (unsigned int)(now.tv_sec * 1000LL + now.tv_nsec / 1000000);
#endif
}

// CONVERTIONS

float
platf::stof(const char* str)
{
  _size nexti = 0;
  return platf::stof(str, nexti);
};
float
platf::stof(const char* str, _size& outi)
{
  const std::string s = std::string(str);
  std::size_t siz = 0;
  float res = std::stof(s, &siz);
  outi = siz;
  return res;
};

double
platf::stod(const char* str)
{
  _size nexti = 0;
  return platf::stod(str, nexti);
};
double
platf::stod(const char* str, _size& outi)
{
  const std::string s = std::string(str);
  std::size_t siz = 0;
  double res = std::stod(s, &siz);
  outi = siz;
  return res;
};

// MEMORY
void*
platf::memcpy(void* destination, const void* source, const _size size)
{
  return memmove(destination, source, size);
};
void*
platf::memset(void* ptr, int val, const _size size)
{
  return ::memset(ptr, val, size);
};

// STRINGS
void
platf::sprintf(char* out, const char* format, ...)
{
  int retval = 0;
  va_list ap;
  va_start(ap, format);
  retval = vsprintf(out, format, ap);
  va_end(ap);
}

void
platf::snprintf(char* out, uint32 maxlen, const char* format, ...)
{
  int retval = 0;
  va_list ap;
  va_start(ap, format);
  retval = vsnprintf(out, maxlen, format, ap);
  va_end(ap);
}

char*
platf::strcpy(char* destination, const char* source)
{
  return ::strcpy(destination, source);
};

char*
platf::strncpy(char* destination, const char* source, const _size count)
{
  return ::strncpy(destination, source, count);
};

int
platf::strlen(const char* string)
{
  return (int)::strlen(string);
};

void
platf::concat(const char* a, const char* b, char* dest)
{
  int len1 = platf::strlen(a);
  int len2 = platf::strlen(b);
  ASSERT(dest != NULL);

  platf::memcpy(dest, a, len1);
  platf::memcpy(dest + len1, b, len2 + 1);
  // return dest;
};

int
platf::strcmp(const char* a, const char* b)
{
  return ::strcmp(a, b);
};

int
platf::stricmp(const char* a, const char* b)
{
  if (a == NULL) {
    a = "";
  }
  if (b == NULL) {
    b = "";
  }
  return ::strcasecmp(a, b);
}

int
platf::strncmp(const char* a, const char* b, const _size count)
{
  return ::strncmp(a, b, count);
}

_size
platf::str_find(const char* needle, const char* haystack, const _size from)
{
  std::string hayst__ = std::string(haystack);
  _size spos = hayst__.find(needle, from);
  if (spos < 0 || spos > hayst__.length()) {
    return cNPOS;
  }
  return spos;
}

_size
platf::str_find_rght(const char* needle,
                    const char* haystack,
                    const _size from_right)
{
  std::string hayst__ = std::string(haystack);
  _size spos = hayst__.rfind(needle, hayst__.size() - from_right);
  if (spos < 0 || spos > hayst__.length()) {
    return cNPOS;
  }
  return spos;
}

_WEB_FILE_::_WEB_FILE_(const char* filename)
  : m_file(NULL)
  , platf::file_ifc(filename)
{}

_WEB_FILE_::~_WEB_FILE_()
{
  if (!m_isClosed)
    close();
}

void
_WEB_FILE_::open(const char* mode)
{
  m_file = fopen(m_filename.cstr(), mode); // rb
  ASSERT(m_file != NULL);
  if (m_file == NULL) {
    // platf::err("The file %s has failed to load!");
    char mess_str_[1024];
    mLOG(platf::log_type::FATAL,
         "The file \"%s\" has failed to load!",
         m_filename.cstr());
    // platf::sprintf(mess_str_,"The file \"%s\" has failed to load!",
    // m_filename.cstr()); platf::(mess_str_);
  }
  m_isClosed = false;
}

_size
_WEB_FILE_::tell()
{
  if (m_file == NULL)
    return 0;
  return ftell(m_file);
}

const _size
_WEB_FILE_::totalSize()
{
  if (m_file == NULL){
    return 0;
  }
  _size currentPos = tell();
  seek(0, platf::seek_origin::END);
  _size fsize = tell();
  seek(currentPos, platf::seek_origin::SET);
  return fsize;
}

_size
_WEB_FILE_::read(void* store, _size size, _size count)
{
  ASSERT(store != NULL);
  if (m_file == NULL)
    return 0;
  return fread(store, size, count, m_file);
}

_size
_WEB_FILE_::write(void* data, const _size size, const _size count)
{
  if (m_file == NULL)
    return 0;
  return fwrite(data, size, count, m_file);
}

int
_WEB_FILE_::seek(const _size offset, platf::seek_origin origin)
{

  int origin_f = SEEK_SET;
  switch (origin) {
    case platf::seek_origin::CUR:
      origin_f = SEEK_CUR;
      break;
    case platf::seek_origin::END:
      origin_f = SEEK_END;
      break;
    default:
      origin_f = SEEK_SET;
      break;
  }
  return fseek(m_file, offset, origin_f);
}

void
_WEB_FILE_::close()
{
  m_isClosed = true;
  if (m_file != NULL)
    fclose(m_file);
};

/*void platf::saveFile(const char *filename, const void *data, const _size
size){
  //do later
}*/

bool
platf::ensure_directory_exists(const char* path)
{
  // each folder on the way to it
  char dir[1024];
  if (path == NULL || ::strlen(path) >= sizeof(dir)) {
    return false;
  }
  ::strcpy(dir, path);
  for (char* c = dir + 1; dir[0] != '\0' && *c != '\0'; ++c) {
    if (*c == '/') {
      *c = '\0';
      mkdir(dir, 0777);
      *c = '/';
    }
  }
  mkdir(dir, 0777);
  struct stat st;
  return stat(dir, &st) == 0 && S_ISDIR(st.st_mode);
}

bool
platf::ensure_directory_for_file(const char* filePath)
{
  const char* slash = filePath != NULL ? strrchr(filePath, '/') : NULL;
  if (slash == NULL || slash == filePath) {
    return filePath != NULL;
  }
  return platf::ensure_directory_exists(std::string(filePath, slash - filePath).c_str());
}

static bool
is_on_disk(const char* filename)
{
  FILE* f = fopen(filename, "rb");
  if (f == NULL) {
    return false;
  }
  fclose(f);
  return true;
}

char
platf::path_separator()
{
  return '/';
}

bool
platf::paths_ignore_case()
{
  return false;
}

bool
platf::is_absolute_path(const char* path)
{
  return path != NULL && (path[0] == '/' || path[0] == '\\');
}

bool
platf::fileExists(const char* filename)
{
  return is_on_disk(filename) || packed_file_exists(filename);
}

bool
platf::file_modification_time(const char* filename, int64* out_mtime_seconds)
{
  if (out_mtime_seconds != NULL) {
    *out_mtime_seconds = 0;
  }
  return false;
}

// . and .., the folder itself and the one above
static bool
is_dots(const char* name)
{
  return name[0] == '.' && (name[1] == '\0' || (name[1] == '.' && name[2] == '\0'));
}

bool
platf::list_folder(const char* path, folder_entry_function entry, void* user)
{
  DIR* dir = path != NULL ? opendir(path) : NULL;
  if (dir == NULL) {
    return false;
  }
  while (struct dirent* found = readdir(dir)) {
    if (is_dots(found->d_name)) {
      continue;
    }
    struct stat st;
    if (fstatat(dirfd(dir), found->d_name, &st, 0) != 0) {
      continue;
    }
    platf::folder_entry e;
    e.name = found->d_name;
    e.is_folder = S_ISDIR(st.st_mode);
    e.size = (int64)st.st_size;
    e.modified = (int64)st.st_mtime;
    entry(e, user);
  }
  closedir(dir);
  return true;
}

bool
platf::is_folder(const char* path)
{
  struct stat st;
  return path != NULL && stat(path, &st) == 0 && (st.st_mode & S_IFMT) == S_IFDIR;
}

void
platf::current_folder(char* out, uint32 out_size)
{
  if (out != NULL && out_size > 0 && getcwd(out, out_size) == NULL) {
    out[0] = '\0';
  }
}

platf::file_ifc*
platf::openFile(const char* filename, const char* mode)
{
  if (packed_file_exists(filename) && !is_on_disk(filename)) {
    platf::file_ifc* packed = open_packed_file(filename, mode);
    if (packed != NULL) {
      return packed;
    }
  }
  _WEB_FILE_* file = new _WEB_FILE_(filename);
  file->open(mode);
  return file;
}

void
platf::discardFile(platf::file_ifc* file)
{
  if (file != NULL) {
    file->close();
    mSAFE_DELETE(file);
  }
}

// platf
void
platf::printgl()
{
  rend::device_ifc* dev = rend::device_ifc::instance();
  if (dev == NULL) {
    return;
  }
  mLOG(platf::log_type::NOTICE,
       "GPU vendor: %s\n",
       dev->info(rend::device_info::VENDOR));
  mLOG(platf::log_type::NOTICE,
       "GPU version: %s\n",
       dev->info(rend::device_info::VERSION));
  mLOG(platf::log_type::NOTICE,
       "GPU renderer: %s\n",
       dev->info(rend::device_info::RENDERER));
  mLOG(platf::log_type::NOTICE,
       "Shading language: %s\n",
       dev->info(rend::device_info::SHADING_LANGUAGE));
}

void
platf::debug_break()
{
}
