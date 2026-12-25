// common desktop headers
#include <iostream>
#include <stdarg.h> //for variable length args
#include <stdio.h>
#include <string.h>
#include <string>
#include <time.h>

#ifdef _WIN32
#include <crtdbg.h>
#include <direct.h>
#include <errno.h>
#include <sys/stat.h>
#else
#include <errno.h>
#include <signal.h>
#include <strings.h>
#include <sys/stat.h>
#endif

// display and gl
#include <GL/glew.h>
#include <SDL2/SDL.h>

#include <engine/rend/device.h>

#include <engine/platf.h>
#include <engine/platf/packed_files.h>
#include "./platfdef.h"


// OUTPUT
static FILE* s_log_file = NULL;

void
platf::log(const char* message, platf::log_type messtype)
{
  printf("%s\n", message);
  fflush(stdout); // keep log lines when output goes to a file and the game is killed
  if (s_log_file != NULL) {
    fprintf(s_log_file, "%s\n", message);
    fflush(s_log_file); // the same, for the log file
  }
}

bool
platf::set_log_file(const char* path)
{
  if (s_log_file != NULL) {
    fclose(s_log_file);
    s_log_file = NULL;
  }
  if (path == NULL || path[0] == '\0') {
    return true;
  }
  s_log_file = fopen(path, "w");
  return s_log_file != NULL;
}

// TIMMING
unsigned int
platf::get_ticks()
{
  return SDL_GetTicks();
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
};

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
#ifdef _WIN32
  return ::_stricmp(a, b);
#else
  return ::strcasecmp(a, b);
#endif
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
  return spos;
}
// TODO: Switch to implementation below, after finished testing other stuff:
/*{
  const char* result = strstr(haystack + from, needle);
  if (result == NULL) {
    return cNPOS;
  }
  return result - haystack;
}*/

_size
platf::str_find_rght(const char* needle,
                    const char* haystack,
                    const _size from_right)
{
  std::string hayst__ = std::string(haystack);
  _size spos = hayst__.rfind(needle, hayst__.size() - from_right);
  return spos;
}

_DESK_FILE_::_DESK_FILE_(const char* filename)
  : m_file(NULL)
  , platf::file_ifc(filename)
{
}

_DESK_FILE_::~_DESK_FILE_()
{
  if (!m_isClosed)
    close();
}

void
_DESK_FILE_::open(const char* mode)
{
  m_file = fopen(m_filename.cstr(), mode); // rb
  ASSERT(m_file != NULL);
  if (m_file == NULL) {
    mLOG(platf::log_type::FATAL,
         "The file \"%s\" has failed to load!",
         m_filename.cstr());
  }
  m_isClosed = false;
}

_size
_DESK_FILE_::tell()
{
  if (m_file == NULL)
    return 0;
  return ftell(m_file);
}

const _size
_DESK_FILE_::totalSize()
{
  if (m_file == NULL) {
    return 0;
  }
  _size currentPos = tell();
  seek(0, platf::seek_origin::END);
  _size fsize = tell();
  seek(currentPos, platf::seek_origin::SET);
  return fsize;
}

_size
_DESK_FILE_::read(void* store, _size size, const _size count)
{
  ASSERT(store != NULL);
  return fread(store, size, count, m_file);
}

_size
_DESK_FILE_::write(void* data, const _size size, const _size count)
{
  if (m_file == NULL)
    return 0;
  return fwrite(data, size, count, m_file);
}

int
_DESK_FILE_::seek(const _size offset, platf::seek_origin origin)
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
_DESK_FILE_::close()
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
  if (path == NULL || path[0] == '\0') {
    return true;
  }

  std::string built;
  const char* c = path;
  for (_size i = 0;; ++i) {
    const char ch = c[i];
    if (ch == '/' || ch == '\\' || ch == '\0') {
      if (!built.empty()) {
#ifdef _WIN32
        if (_mkdir(built.c_str()) != 0 && errno != EEXIST) {
          return false;
        }
#else
        if (mkdir(built.c_str(), 0755) != 0 && errno != EEXIST) {
          return false;
        }
#endif
      }
      if (ch == '\0') {
        break;
      }
      if (!built.empty()) {
        built += '/';
      }
      continue;
    }
    built += ch;
  }
  return true;
}

bool
platf::ensure_directory_for_file(const char* filePath)
{
  if (filePath == NULL || filePath[0] == '\0') {
    return true;
  }

  const _size len = strlen(filePath);
  _size lastSep = len;
  for (_size i = len; i > 0; --i) {
    if (filePath[i - 1] == '/' || filePath[i - 1] == '\\') {
      lastSep = i - 1;
      break;
    }
  }
  if (lastSep == 0 || lastSep == cNPOS) {
    return true;
  }

  structs::string dirPath = structs::string(filePath).substr(0, lastSep);
  return ensure_directory_exists(dirPath.cstr());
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
#ifdef _WIN32
  return '\\';
#else
  return '/';
#endif
}

bool
platf::paths_ignore_case()
{
#ifdef _WIN32
  return true;
#else
  return false;
#endif
}

bool
platf::is_absolute_path(const char* path)
{
  if (path == NULL || path[0] == '\0') {
    return false;
  }
  if (path[0] == '/' || path[0] == '\\') {
    return true;
  }
#ifdef _WIN32
  return path[1] == ':';
#else
  return false;
#endif
}

bool
platf::fileExists(const char* filename)
{
  return is_on_disk(filename) || packed_file_exists(filename);
}

bool
platf::file_modification_time(const char* filename, int64* out_mtime_seconds)
{
  if (filename == NULL || out_mtime_seconds == NULL) {
    return false;
  }
  struct stat st;
  if (stat(filename, &st) != 0) {
    return false;
  }
  *out_mtime_seconds = (int64)st.st_mtime;
  return true;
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
  _DESK_FILE_* file = new _DESK_FILE_(filename);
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
#ifdef _WIN32
  _CrtDbgBreak();
#else
  raise(SIGTRAP);
#endif
}
