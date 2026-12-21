#include "./diligent_platform.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <GL/glew.h>

#include <RefCntAutoPtr.hpp>

#if GL_SUPPORTED || GLES_SUPPORTED
#include <EngineFactoryOpenGL.h>
#include <DeviceContextGL.h>
#include <SwapChainGL.h>
#endif

#include <RenderDevice.h>
#include <DeviceContext.h>
#include <SwapChain.h>
#include <GraphicsTypes.h>

using namespace Diligent;

namespace rend {
namespace diligent_backend {

namespace {

struct platform_state
{
  RefCntAutoPtr<IRenderDevice> render_device;
  RefCntAutoPtr<IDeviceContext> immediate_ctx;
  RefCntAutoPtr<ISwapChain> swap_chain;
  bool initialized;
};

platform_state s_platform;

static bool
create_opengl_platform(const NativeWindow& native_window)
{
#if GL_SUPPORTED || GLES_SUPPORTED
  auto* factory = GetEngineFactoryOpenGL();
  if (factory == NULL) {
    return false;
  }

  SwapChainDesc swap_chain_desc;
  swap_chain_desc.ColorBufferFormat = TEX_FORMAT_RGBA8_UNORM;
  EngineGLCreateInfo engine_ci;
  engine_ci.Window = native_window;
  IDeviceContext* immediate_ctx = nullptr;
  factory->CreateDeviceAndSwapChainGL(engine_ci,
                                      &s_platform.render_device,
                                      &immediate_ctx,
                                      swap_chain_desc,
                                      &s_platform.swap_chain);
  if (!s_platform.render_device || !s_platform.swap_chain ||
      immediate_ctx == nullptr) {
    return false;
  }
  s_platform.immediate_ctx.Attach(immediate_ctx);
  return true;
#else
  (void)native_window;
  return false;
#endif
}

static void
sync_gl_context()
{
#if GL_SUPPORTED || GLES_SUPPORTED
  if (!s_platform.immediate_ctx) {
    return;
  }
  RefCntAutoPtr<IDeviceContextGL> ctx_gl(s_platform.immediate_ctx, IID_DeviceContextGL);
  if (ctx_gl) {
    ctx_gl->UpdateCurrentGLContext();
  }
#endif
}

}

bool
platform_init(void* native_window, uint32 width, uint32 height)
{
  if (s_platform.initialized) {
    return true;
  }
  if (native_window == NULL) {
    return false;
  }

  NativeWindow window;
#if defined(_WIN32)
  window.hWnd = native_window;
#else
  window.pDisplay = NULL;
  window.WindowId = reinterpret_cast<size_t>(native_window);
#endif

  if (!create_opengl_platform(window)) {
    return false;
  }

  sync_gl_context();

  // our shaders write gamma-corrected colour already; Diligent turns the
  // conversion on at start, which would apply it twice
  glDisable(GL_FRAMEBUFFER_SRGB);

  if (width > 0 && height > 0 && s_platform.swap_chain) {
    s_platform.swap_chain->Resize(width, height);
  }

  s_platform.initialized = true;
  return true;
}

void
platform_shutdown()
{
  s_platform.swap_chain.Release();
  s_platform.immediate_ctx.Release();
  s_platform.render_device.Release();
  s_platform.initialized = false;
}

bool
platform_is_initialized()
{
  return s_platform.initialized;
}

void
platform_sync_gl_context()
{
  sync_gl_context();
}

void
platform_resize(uint32 width, uint32 height)
{
  if (!s_platform.initialized || !s_platform.swap_chain || width == 0 ||
      height == 0) {
    return;
  }
  s_platform.swap_chain->Resize(width, height);
}

void
platform_bind_backbuffer()
{
  if (!s_platform.initialized || !s_platform.swap_chain) {
    return;
  }
  sync_gl_context();
#if GL_SUPPORTED || GLES_SUPPORTED
  RefCntAutoPtr<ISwapChainGL> swap_gl(s_platform.swap_chain, IID_SwapChainGL);
  if (swap_gl) {
    glBindFramebuffer(GL_FRAMEBUFFER, swap_gl->GetDefaultFBO());
  } else {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
  }
#else
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
#endif
}

void
platform_present()
{
  if (!s_platform.initialized || !s_platform.swap_chain) {
    return;
  }
  sync_gl_context();
  s_platform.swap_chain->Present();
}

}
}
