#include "./abstrfile.h"

namespace platf {

static _size
find_last_dir_sep_index(const char* filename)
{
  _size sepIndex = platf::str_find_rght("/", filename, 0);
  if (sepIndex == cNPOS) {
    sepIndex = platf::str_find_rght("\\", filename, 0);
  }
  return sepIndex;
}

structs::string
file_get_dir(const char* filename)
{
  // shitty dir extract
  _size sepIndex = find_last_dir_sep_index(filename);
  if (sepIndex != cNPOS) {
    return structs::string(filename, 0, sepIndex + 1);
  }
  return NULL_STR;
}

structs::string
file_get_ext(const char* filename)
{
  // shitty ext extract
  if (filename == NULL || filename[0] == '\0') {
    return NULL_STR;
  }

  // First find the index of the last dir separator.
  _size lastDirSepIndex = find_last_dir_sep_index(filename);

  _size fileNameEnd = strlen(filename);
  _size sepIndex = fileNameEnd;

  // Support a max of two extensions
  for (int i = 0; i < 2; ++i) {
    _size newSepIndex =
      platf::str_find_rght(".", filename, fileNameEnd - sepIndex);
    if (newSepIndex != cNPOS &&
        (lastDirSepIndex == cNPOS || newSepIndex > lastDirSepIndex)) {
      sepIndex = newSepIndex;
    }
  }
  if (sepIndex < fileNameEnd) {
    return structs::string(filename, sepIndex + 1, fileNameEnd);
  }
  return NULL_STR;
}

file_ifc::file_ifc(const char* filename)
  : m_isClosed(true)
{
  m_filename = structs::string(filename);
  m_dir = file_get_dir(filename);
  m_ext = file_get_ext(filename);
}

file_ifc::~file_ifc(){};

}
