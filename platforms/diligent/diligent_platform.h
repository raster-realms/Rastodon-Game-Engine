#ifndef REND_BACKENDS_DILIGENT_DILIGENT_PLATFORM_H_
#define REND_BACKENDS_DILIGENT_DILIGENT_PLATFORM_H_

#include "engine/ext.h"

namespace rend {
namespace diligent_backend {

bool platform_init(void* native_window, uint32 width, uint32 height);
void platform_shutdown();
bool platform_is_initialized();
void platform_sync_gl_context();
void platform_resize(uint32 width, uint32 height);
void platform_bind_backbuffer();
void platform_present();

}
}

#endif
