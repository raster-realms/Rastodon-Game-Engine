#ifndef REND_TEXTURE_3D_H_
#define REND_TEXTURE_3D_H_

#include "./types.h"

namespace rend {

// a volume of RGBA float texels, smoothed between them and clamped at its
// edges (or repeating, see set_repeating_cube); from device_ifc::create_texture_3d()
class texture_3d_ifc
{
public:
  virtual ~texture_3d_ifc() {}

  virtual TextureHandle handle() const = 0;
  virtual uint32 width() const = 0;
  virtual uint32 height() const = 0;
  virtual uint32 depth() const = 0;

  // a new size and its texels (NULL: left undefined)
  virtual void set_image(uint32 width,
                         uint32 height,
                         uint32 depth,
                         const float* rgba) = 0;
  // a cube of 8 bit texels that repeats in every direction, its content to be
  // drawn (bind_layer_target)
  virtual void set_repeating_cube(uint32 size) = 0;
  // the whole volume, 4 floats a texel: at least floatCount of room
  virtual void read_rgba_float(float* data, _size floatCount) = 0;

  virtual void bind(uint32 unit) = 0;

  // draw into one layer from now on, the viewport set to its size; false if
  // it can't be drawn to. The framebuffer bound before is the caller's to
  // put back
  virtual bool bind_layer_target(uint32 layer) = 0;
};

}

#endif
