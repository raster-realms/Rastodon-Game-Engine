#ifndef REND_BACKENDS_DILIGENT_DILIGENT_DEVICE_H_
#define REND_BACKENDS_DILIGENT_DILIGENT_DEVICE_H_

#include <engine/rend/device.h>

namespace rend {
namespace diligent_backend {

class diligent_device : public device_ifc
{
public:
  diligent_device();
  ~diligent_device() override;

  void finish() override;
  const char* info(device_info what) override;
  context_ifc* immediate_context() override;
  texture_3d_ifc* create_texture_3d() override;

  bool initialize(void* native_window, uint32 width, uint32 height);
  void resize(uint32 width, uint32 height);
  bool render_fullscreen_spike();
  void present();

private:
  class diligent_context* m_context;
  struct impl;
  impl* m_impl;
};

bool init_device(void* native_window, uint32 width, uint32 height);

}
}

#endif
