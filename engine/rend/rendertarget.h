#ifndef REND_RENDERTARGET_H_
#define REND_RENDERTARGET_H_

#include "./types.h"

namespace rend {

class texture_ifc;

class render_target_ifc
{
public:
  virtual ~render_target_ifc() {}

  virtual RenderTargetHandle handle() const = 0;
  virtual void bind() = 0;
  virtual void unbind() = 0;
  virtual texture_ifc* color_attachment(uint32 index) = 0;
  virtual texture_ifc* depth_attachment() = 0;
};

}

#endif
