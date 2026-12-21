#ifndef REND_BACKENDS_DILIGENT_DILIGENT_SDL_WINDOW_H_
#define REND_BACKENDS_DILIGENT_DILIGENT_SDL_WINDOW_H_

#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>

namespace rend {
namespace diligent_backend {

inline void*
get_native_window_handle(SDL_Window* window)
{
  SDL_SysWMinfo wminfo;
  SDL_VERSION(&wminfo.version);
  if (!SDL_GetWindowWMInfo(window, &wminfo)) {
    return NULL;
  }

#if defined(_WIN32)
  return static_cast<void*>(wminfo.info.win.window);
#elif defined(__linux__)
  return reinterpret_cast<void*>(wminfo.info.x11.window);
#else
  return NULL;
#endif
}

}
}

#endif
