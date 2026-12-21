#include <engine/rend/helpers.h>

#include "../../rend_init.h"
#include "../../input.h"
#include "../../platf.h"

#include "./webdisplay.h"

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#include <GL/glew.h>

// current active web display
web_display* web_display::active_display = NULL;

web_display::web_display(const int width,
                       const int height,
                       const structs::string& title,
                       const structs::string& displElemId)
  : display(width, height, title)
  , m_displayElementId(displElemId)
  , m_context(0)
{
}

web_display::~web_display()
{
  if (m_context != NULL) {
    emscripten_webgl_destroy_context(m_context);
  }
}

void
web_display::init()
{
  EmscriptenWebGLContextAttributes attrs;

  emscripten_webgl_init_context_attributes(&attrs);
  attrs.alpha = true;
  attrs.depth = true;
  attrs.enableExtensionsByDefault = true;
  attrs.antialias = false;
  attrs.premultipliedAlpha = false;
  attrs.preserveDrawingBuffer = false;
  attrs.explicitSwapControl = true;
  attrs.renderViaOffscreenBackBuffer = true;
  attrs.majorVersion = 2;

  m_context =
    emscripten_webgl_create_context(m_displayElementId.cstr(), &attrs);
  // emscripten_set_resize_callback(0 /* Window */, this, false, OnResize);

  emscripten_webgl_make_context_current(m_context);

  // emscripten_set_blur_callback("#window", NULL, false, OnBlur);
  // emscripten_set_focus_callback("#window", NULL, false, OnFocus);
  // Update();
  // ContextRestored();
  // brite::Platform::instance->Focus();

  if (m_context == NULL) {
    mLOG_FATAL("Failed to initialize web gl context!");
    return;
  }

  engine_rend_init();

  // display is opened
  m_isClosed = false;

  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);
  ctx->set_depth_test(true);
  ctx->set_cull_face(true);
  ctx->set_cull_mode(rend::cull_mode::CULL_BACK);
  ctx->set_blend(true);
  ctx->set_blend_func(rend::blend_factor::BLEND_SRC_ALPHA,
                      rend::blend_factor::BLEND_ONE_MINUS_SRC_ALPHA);

  // attach wasm event handlers
  // rig keyboard callbacks
  emscripten_set_keydown_callback(
    "#window", NULL, false, web_display::handle_keyevent);
  emscripten_set_keypress_callback(
    "#window", NULL, false, web_display::handle_keyevent);
  emscripten_set_keyup_callback(
    "#window", NULL, false, web_display::handle_keyevent);
  // rig display callbacks
  emscripten_set_resize_callback(
    m_displayElementId.cstr(), NULL, false, web_display::handle_resize);

  // init size measure
  on_canvas_resize();
}

void
web_display::begin_frame()
{
}

void
web_display::end_frame()
{
  emscripten_webgl_commit_frame();
}

// fullscreen
bool
web_display::isFullscreen()
{
  EmscriptenFullscreenChangeEvent status;
  emscripten_get_fullscreen_status(&status);
  return status.isFullscreen;
}

// WASM event handlers
EM_BOOL
web_display::handle_fullscreen_toggle(int eventType,
                                     const void* reserved,
                                     void* userData)
{
  ASSERT(active_display != NULL);
  active_display->on_canvas_resize();
  return 1;
}
EM_BOOL
web_display::handle_resize(int eventType,
                          const EmscriptenUiEvent* e,
                          void* userData)
{
  ASSERT(web_display::active_display != NULL);
  web_display::active_display->on_canvas_resize();
  return 1;
}
EM_BOOL
web_display::handle_keyevent(int eventType,
                            const EmscriptenKeyboardEvent* keyEvent,
                            void* userData)
{
  int code = keyCodeToInputKey_impl(keyEvent->keyCode);
  input::button_state keyState = (eventType == EMSCRIPTEN_EVENT_KEYDOWN)
                                   ? input::button_state::PRESSED
                                   : input::button_state::RELEASED;
  // TODO: Add modkeys
  input::keyboard::trigger((input::keyboard::key_code)code,
                           keyState,
                           input::keyboard::mod_keys::MODKEY_NONE);
  return true;
}

void
web_display::toggleFullscreen(const bool setfullscreen)
{
  EM_ASM(JSEvents.inEventHandler = true);
  EM_ASM(JSEvents.currentEventHandler = { allowsDeferredCalls : true });

  if (!isFullscreen() && setfullscreen) {
    EmscriptenFullscreenStrategy s;
    s.scaleMode = EMSCRIPTEN_FULLSCREEN_SCALE_STRETCH;
    s.canvasResolutionScaleMode = EMSCRIPTEN_FULLSCREEN_CANVAS_SCALE_HIDEF;
    s.filteringMode = EMSCRIPTEN_FULLSCREEN_FILTERING_DEFAULT;
    s.canvasResizedCallback = web_display::handle_fullscreen_toggle;
    emscripten_request_fullscreen_strategy(m_displayElementId.cstr(), 0, &s);
  } else if (!setfullscreen) {
    // LOG("exit fs\n");
    emscripten_exit_fullscreen();
  }
}

void
web_display::clear(const float r, const float g, const float b, const float a)
{
  rend::context_ifc* ctx = rend::context();
  ctx->set_clear_color(r, g, b, a);
  ctx->clear_color_and_depth();
}

void
web_display::setCursorPos(const int x, const int y)
{
  ASSERT(false);
}

void
web_display::update()
{
  // handle canvas events
  handle_canvas();
}

int
web_display::inputKeyToKeyCode(int inputKey)
{
  return -1.0f;
}

int
web_display::keyCodeToInputKey(int inputKey)
{
  return web_display::keyCodeToInputKey_impl(inputKey);
}

math::vec2
web_display::getMousePos(bool norm)
{
}

/*
void web_display::handle_joystick()
{
}
*/

void
web_display::handle_canvas()
{
  // canvas_size_poll();
}

void
web_display::on_canvas_resize()
{
  double w = 0.0, h = 0.0;
  emscripten_get_element_css_size(m_displayElementId.cstr(), &w, &h);

  uint32 nwdth = (uint32)w;
  uint32 nhght = (uint32)h;
  // halfWidth_ = widthInt_ * 0.5f;
  // halfHeight_ = heightInt_ * 0.5f;

  /*
  //const char* displayId= m_displayElementId.cstr();
  EM_ASM_({
    const display = document.querySelector("#"+$2);
    display.width = $0;
    display.height = $1;
    display.tabIndex = 0
  }, widthInt_, heightInt_, displayId);
  */

  if (m_width != nwdth || m_height != nhght) {
    emscripten_set_canvas_element_size(m_displayElementId.cstr(), nwdth, nhght);
    // update window sizes
    m_width = nwdth;
    m_height = nhght;

    if (rend::context() != NULL) {
      rend::context()->set_viewport(
        rend::viewport{ 0, 0, (int32)nwdth, (int32)nhght });
    }

    for (uint32 ri = 0; ri < __receivers.size(); ri++) {
      platf::display_hndl* handl_ = __receivers[ri];
      if (handl_ != NULL)
        handl_->on_window_resize(nwdth, nhght);
    }
  }
}

#include "./webdisplay_keycodes_impl.h"