#ifndef REND_VERTEX_LAYOUT_H_
#define REND_VERTEX_LAYOUT_H_

#include "./types.h"

namespace rend {

class vertex_layout_ifc
{
public:
  virtual ~vertex_layout_ifc() {}

  virtual VertexLayoutHandle handle() const = 0;
  virtual void bind() const = 0;
  virtual void unbind() const = 0;
  virtual void bind_buffer(buffer_target target,
                           BufferHandle buffer,
                           uint32 slot) = 0;
  virtual void set_attribute(const vertex_attribute_desc& desc) = 0;
  virtual void enable_attribute(uint32 location) = 0;
};

}

#endif
