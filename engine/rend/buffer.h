#ifndef REND_BUFFER_H_
#define REND_BUFFER_H_

#include "./types.h"

namespace rend {

class buffer_ifc
{
public:
  virtual ~buffer_ifc() {}

  virtual BufferHandle handle() const = 0;
  virtual buffer_target target() const = 0;
  virtual void bind() const = 0;
  virtual void unbind() const = 0;
  virtual void upload(const void* data, _size size, buffer_usage usage) = 0;
  virtual void sub_upload(_size offset, const void* data, _size size) = 0;
};

}

#endif
