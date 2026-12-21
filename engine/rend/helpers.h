#ifndef REND_HELPERS_H_
#define REND_HELPERS_H_

#include "./device.h"

namespace rend {

inline context_ifc*
context()
{
  device_ifc* device = device_ifc::instance();
  return device != NULL ? device->immediate_context() : NULL;
}

}

#endif