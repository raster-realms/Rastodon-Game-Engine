#include "./packed_files.h"
#include "./abstrfile.h"

#include "../macros.h"
#include "../platf.h"

#include <zip.h>

#include <map>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

// a zip with the files, made by the build (pack_files.cmake)
extern const unsigned char engine_packed_files[];
extern const unsigned int engine_packed_files_size;

namespace platf {

static std::string s_dir; // the data folder, ends with a slash
static std::map<std::string, int> s_files; // path in the data folder to the index in the zip

// "a/./b/../c" is "a/c"
static std::string
tidy(const char* path)
{
  std::vector<std::string> parts;
  const bool rooted = path[0] == '/' || path[0] == '\\';
  std::string part;
  for (const char* c = path;; ++c) {
    if (*c != '/' && *c != '\\' && *c != '\0') {
      part += *c;
      continue;
    }
    if (part == ".." && !parts.empty() && parts.back() != "..") {
      parts.pop_back();
    } else if (!part.empty() && part != ".") {
      parts.push_back(part);
    }
    part.clear();
    if (*c == '\0') {
      break;
    }
  }
  std::string out = rooted ? "/" : "";
  for (size_t i = 0; i < parts.size(); ++i) {
    out += (i > 0 ? "/" : "") + parts[i];
  }
  return out;
}

void
set_packed_files_dir(const char* dir)
{
  s_dir = tidy(dir != NULL ? dir : "");
  if (!s_dir.empty() && s_dir != "/") {
    s_dir += "/";
  }
  if (!s_files.empty()) {
    return;
  }
  zip_t* zip = zip_stream_open((const char*)engine_packed_files, engine_packed_files_size, 0, 'r');
  ASSERT(zip != NULL);
  const int count = zip != NULL ? zip_entries_total(zip) : 0;
  for (int i = 0; i < count; ++i) {
    if (zip_entry_openbyindex(zip, i) == 0) {
      if (zip_entry_isdir(zip) == 0) {
        s_files[zip_entry_name(zip)] = i;
      }
      zip_entry_close(zip);
    }
  }
  if (zip != NULL) {
    zip_stream_close(zip);
  }
}

// -1: it is not packed
static int
find_packed(const char* filename)
{
  if (filename == NULL || s_files.empty()) {
    return -1;
  }
  const std::string path = tidy(filename);
  if (path.compare(0, s_dir.size(), s_dir) != 0) {
    return -1;
  }
  const std::map<std::string, int>::const_iterator found = s_files.find(path.substr(s_dir.size()));
  return found != s_files.end() ? found->second : -1;
}

bool
packed_file_exists(const char* filename)
{
  return find_packed(filename) >= 0;
}

class packed_file : public file_ifc
{
public:
  packed_file(const char* filename, int index)
    : file_ifc(filename)
    , m_index(index)
    , m_at(0)
  {
  }

  void open(const char* mode) override
  {
    zip_t* zip = zip_stream_open((const char*)engine_packed_files, engine_packed_files_size, 0, 'r');
    if (zip == NULL || zip_entry_openbyindex(zip, m_index) != 0) {
      ASSERT(false);
      return;
    }
    m_bytes.resize((size_t)zip_entry_size(zip));
    if (!m_bytes.empty()) {
      zip_entry_noallocread(zip, &m_bytes[0], m_bytes.size());
    }
    zip_entry_close(zip);
    zip_stream_close(zip);

    if (strchr(mode, 'b') == NULL) { // text: the line ends as on a disk
      size_t kept = 0;
      for (size_t i = 0; i < m_bytes.size(); ++i) {
        if (m_bytes[i] != '\r') {
          m_bytes[kept++] = m_bytes[i];
        }
      }
      m_bytes.resize(kept);
    }
    m_at = 0;
    m_isClosed = false;
  }

  _size tell() override { return m_at; }
  const _size totalSize() override { return (_size)m_bytes.size(); }

  _size read(void* store, const _size size, const _size count) override
  {
    if (size == 0) {
      return 0;
    }
    _size whole = ((_size)m_bytes.size() - m_at) / size;
    whole = whole < count ? whole : count;
    if (whole > 0) {
      ::memcpy(store, &m_bytes[m_at], whole * size);
      m_at += whole * size;
    }
    return whole;
  }

  _size write(void*, const _size, const _size) override { return 0; }

  int seek(const _size offset, platf::seek_origin origin) override
  {
    const _size size = (_size)m_bytes.size();
    const _size from = origin == platf::seek_origin::CUR ? m_at : origin == platf::seek_origin::END ? size : 0;
    if (from + offset > size) {
      return -1;
    }
    m_at = from + offset;
    return 0;
  }

  void close() override { m_isClosed = true; }

private:
  const int m_index;
  std::vector<char> m_bytes;
  _size m_at;
};

file_ifc*
open_packed_file(const char* filename, const char* mode)
{
  if (mode == NULL || mode[0] != 'r' || strchr(mode, '+') != NULL) {
    return NULL;
  }
  const int index = find_packed(filename);
  if (index < 0) {
    return NULL;
  }
  packed_file* file = new packed_file(filename, index);
  file->open(mode);
  return file;
}

}
