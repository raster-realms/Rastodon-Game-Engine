#ifndef REND_DEVICE_H_
#define REND_DEVICE_H_

#include "./context.h"

namespace rend {

// what a device says about itself, for the start-up log
enum class device_info
{
  VENDOR,
  VERSION,
  RENDERER,
  SHADING_LANGUAGE
};

class texture_3d_ifc;

class device_ifc
{
public:
  virtual ~device_ifc() {}

  virtual void finish() = 0;
  virtual const char* info(device_info what) = 0;
  virtual context_ifc* immediate_context() = 0;
  // the caller deletes it; NULL where the backend has none yet
  virtual texture_3d_ifc* create_texture_3d() = 0;

  static device_ifc* instance();
  static void set_instance(device_ifc* device);
};

}

#endif
