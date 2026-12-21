#ifndef ENGINE_DATA_RES_STREAM_H_
#define ENGINE_DATA_RES_STREAM_H_

#include "../../ext.h"
#include "../../platf.h"

namespace res {

class stream
{
public:
  stream(void* data, const _size size);
  stream(platf::file_ifc* file);
  ~stream();
  inline _size size() const { return m_size; }
  inline char* data() { return m_data; }
  inline _size pos() const { return m_pos; }

  void set_pos(const _size pos);
  void seek(const _size offset);
  void read_raw(void* data, const _size bytesCount);

  template<typename T>
  inline T& read(T& x)
  {
    read_raw(&x, sizeof(x));
    return x;
  }
  template<typename T>
  inline T* read_to_end(T* a)
  {
    if (m_size > 0) {
      read_raw(a, m_size);
    } else {
      a = NULL;
    }
    return a;
  }
  template<typename T>
  inline T* read(T* a, const _size count)
  {
    if (count) {
      read_raw(a, count * sizeof(T));
    } else {
      a = NULL;
    }
    return a;
  }
  inline void write(void* data, const _size size, const _size count)
  {
    if (count == 0) {
      return;
    }
    if (m_file != NULL) {
      m_file->write(data, size, count);
    }
  }

private:
  platf::file_ifc* m_file;
  char* m_data;
  _size m_size, m_pos;
};

}
#endif
