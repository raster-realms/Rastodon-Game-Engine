#include <engine/rend/device.h>

namespace rend {

static device_ifc* s_device = NULL;

device_ifc*
device_ifc::instance()
{
  return s_device;
}

void
device_ifc::set_instance(device_ifc* device)
{
  s_device = device;
}

}
