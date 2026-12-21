#ifndef ENGINE_PLATF_ABSTRFILE_H_
#define ENGINE_PLATF_ABSTRFILE_H_

// #include <stdlib.h>
#include "../ext.h"
#include "../macros.h"
#include "../structs/string.h"

namespace platf {

enum seek_origin
{
  SET = 1,
  CUR = 2,
  END = 3
};

structs::string
file_get_dir(const char* filename);

structs::string
file_get_ext(const char* filename);

class file_ifc
{
public:
  file_ifc(const char* filename);
  virtual ~file_ifc();
  inline const structs::string& filename() const { return m_filename; }
  inline const structs::string& dir() const { return m_dir; }
  inline const structs::string& ext() const { return m_ext; }
  inline const bool isClosed() const { return m_isClosed; }
  virtual void open(const char* mode) = 0;
  virtual _size tell() = 0;
  virtual const _size totalSize() = 0;
  virtual _size read(void* store, const _size size, const _size count) = 0;
  virtual _size write(void* data, const _size size, const _size count) = 0;
  virtual int seek(const _size offset, platf::seek_origin origin) = 0;
  virtual void close() = 0;

protected:
  structs::string m_filename;
  structs::string m_dir;
  structs::string m_ext;
  bool m_isClosed;
};
}
#endif
