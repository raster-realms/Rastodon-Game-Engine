#ifndef GAME_PLATFDEF_H_
#define GAME_PLATFDEF_H_

#include <engine/platf.h>

class _DESK_FILE_: public platf::file_ifc
{
public:
  _DESK_FILE_(const char* filename);
  virtual ~_DESK_FILE_();
  virtual void open(const char* mode);
  virtual _size tell();
  virtual const _size totalSize();
  virtual _size read(void* store, const _size size, const _size count);
  virtual _size write(void* data, const _size size, const _size count);
  virtual int seek(const _size offset, platf::seek_origin);
  virtual void close();
private:
  FILE* m_file;
};

#endif
