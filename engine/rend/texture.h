#ifndef REND_TEXTURE_H_
#define REND_TEXTURE_H_

#include "./types.h"

namespace rend {

class texture_ifc
{
public:
  virtual ~texture_ifc() {}

  virtual TextureHandle handle() const = 0;
  virtual void bind(unsigned int unit) = 0;
  virtual uint32 width() const = 0;
  virtual uint32 height() const = 0;
  virtual texture_format format() const = 0;
  virtual void read_pixels_rgba_float(float* data, _size floatCount) = 0;
  virtual void upload_sub_image(uint32 x,
                                uint32 y,
                                uint32 width,
                                uint32 height,
                                const void* pixels) = 0;
};

}

#endif