#include <engine/rend/helpers.h>

#include <engine/rend_init.h>
#include <engine/input.h>
#include <engine/platf.h>

#include "./webdisplay.h"

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#include <GL/glew.h>

#include <string.h>

// current active web display
web_display* web_display::active_display = NULL;

// The browser tells of keys and buttons between frames, and the game looks at
// them once a frame: one that goes down and up again before that stays down for
// a frame, or the game would never see it.
namespace {

struct held
{
  bool fresh;  // went down since the last frame
  bool let_go; // and up again: to be told at a later frame
};

held s_keys[input::keyboard::KEY_SIZE] = {};
held s_buttons[input::mouse::BUTTON_SIZE] = {};

// is it told now?
bool
change(held& h, bool down)
{
  if (down) {
    h.fresh = true;
    h.let_go = false;
    return true;
  }
  h.let_go = h.fresh;
  return !h.fresh;
}

// each frame: is it let go now?
bool
frame_passed(held& h)
{
  if (h.fresh) {
    h.fresh = false;
    return false;
  }
  const bool now = h.let_go;
  h.let_go = false;
  return now;
}

// the picture's pixels for one of the page's. A phone's page is small (some
// 390 high): there the picture is made finer, so that a game's interface has
// the room it has on a desktop
double s_scale = 1.0;
const double LEAST_HEIGHT = 720.0;

void
mouse_button(input::mouse::button_code button, bool down)
{
  if (change(s_buttons[button], down)) {
    input::mouse::triggerbutton(
      button, down ? input::button_state::PRESSED : input::button_state::RELEASED);
  }
}

void
tell_let_go()
{
  for (int k = 0; k < input::keyboard::KEY_SIZE; ++k) {
    if (frame_passed(s_keys[k])) {
      input::keyboard::trigger((input::keyboard::key_code)k,
                               input::button_state::RELEASED,
                               input::keyboard::modstate);
    }
  }
  for (int b = 0; b < input::mouse::BUTTON_SIZE; ++b) {
    if (frame_passed(s_buttons[b])) {
      input::mouse::triggerbutton((input::mouse::button_code)b, input::button_state::RELEASED);
    }
  }
}

} // namespace

// the page's canvas is the window
platf::display*
platf::make_display(const int width, const int height, const structs::string& title)
{
  return new web_display(width, height, title, "#canvas");
}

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
  if (active_display == this) {
    active_display = NULL;
  }
  if (m_context != 0) {
    emscripten_webgl_destroy_context(m_context);
  }
}

static bool (*s_frame)() = NULL;

static void
browser_frame()
{
  if (!s_frame()) {
    emscripten_cancel_main_loop();
  }
}

void
web_display::run(bool (*frame)())
{
  s_frame = frame;
  emscripten_set_main_loop(browser_frame, 0, true);
}

void
web_display::init()
{
  EmscriptenWebGLContextAttributes attrs;

  emscripten_webgl_init_context_attributes(&attrs);
  attrs.alpha = false;
  attrs.depth = true;
  attrs.enableExtensionsByDefault = true;
  attrs.antialias = false;
  attrs.premultipliedAlpha = false;
  attrs.preserveDrawingBuffer = false;
  attrs.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
  attrs.majorVersion = 2;

  m_context =
    emscripten_webgl_create_context(m_displayElementId.cstr(), &attrs);
  // emscripten_set_resize_callback(0 /* Window */, this, false, OnResize);

  emscripten_webgl_make_context_current(m_context);

  if (m_context == 0) {
    mLOG_FATAL("Failed to initialize web gl context!");
    return;
  }

  engine_rend_init();
  active_display = this;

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

  const char* canvas = m_displayElementId.cstr();
  emscripten_set_keydown_callback(
    EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, false, web_display::handle_keyevent);
  emscripten_set_keyup_callback(
    EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, false, web_display::handle_keyevent);
  emscripten_set_blur_callback(
    EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, false, web_display::handle_blur);
  emscripten_set_resize_callback(
    EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, false, web_display::handle_resize);
  emscripten_set_mousedown_callback(canvas, NULL, false, web_display::handle_mouse);
  emscripten_set_mousemove_callback(canvas, NULL, false, web_display::handle_mouse);
  // (let go anywhere: a button is not left down)
  emscripten_set_mouseup_callback(
    EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, false, web_display::handle_mouse);
  emscripten_set_wheel_callback(canvas, NULL, false, web_display::handle_wheel);
  emscripten_set_touchstart_callback(canvas, NULL, false, web_display::handle_touch);
  emscripten_set_touchmove_callback(canvas, NULL, false, web_display::handle_touch);
  emscripten_set_touchend_callback(canvas, NULL, false, web_display::handle_touch);
  emscripten_set_touchcancel_callback(canvas, NULL, false, web_display::handle_touch);

  // (a phone or a tablet: fingers, no mouse)
  input::touch::screen =
    EM_ASM_INT({ return window.matchMedia("(pointer: coarse)").matches ? 1 : 0; }) != 0;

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
  // (the browser shows the canvas once the frame returns to it)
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
  const int code = keyCodeToInputKey_impl(keyEvent->keyCode);
  if (code == input::keyboard::KEY_NONE) {
    return 0; // the browser's own
  }
  if (!change(s_keys[code], eventType == EMSCRIPTEN_EVENT_KEYDOWN)) {
    return 1;
  }
  const input::button_state keyState = (eventType == EMSCRIPTEN_EVENT_KEYDOWN)
                                         ? input::button_state::PRESSED
                                         : input::button_state::RELEASED;
  const int mods =
    (keyEvent->shiftKey ? input::keyboard::MODKEY_LSHIFT : 0) |
    (keyEvent->ctrlKey ? input::keyboard::MODKEY_LCTRL : 0) |
    (keyEvent->altKey ? input::keyboard::MODKEY_LALT : 0) |
    (keyEvent->metaKey ? input::keyboard::MODKEY_LMETA : 0);
  input::keyboard::trigger((input::keyboard::key_code)code,
                           keyState,
                           (input::keyboard::mod_keys)mods);
  return 1;
}

EM_BOOL
web_display::handle_mouse(int eventType, const EmscriptenMouseEvent* e, void* userData)
{
  if (eventType != EMSCRIPTEN_EVENT_MOUSEUP) { // (that one is the window's)
    input::mouse::mx = (int)(e->targetX * s_scale);
    input::mouse::my = (int)(e->targetY * s_scale);
  }
  if (eventType == EMSCRIPTEN_EVENT_MOUSEMOVE) {
    return 1;
  }
  const input::mouse::button_code button =
    e->button == 0   ? input::mouse::BUTTON_LEFT
    : e->button == 1 ? input::mouse::BUTTON_MIDDLE
                     : input::mouse::BUTTON_RIGHT;
  mouse_button(button, eventType == EMSCRIPTEN_EVENT_MOUSEDOWN);
  return 0; // (so that the page gets the keyboard)
}

EM_BOOL
web_display::handle_wheel(int eventType, const EmscriptenWheelEvent* e, void* userData)
{
  input::mouse::triggerwheel(e->deltaX > 0.0 ? 1 : e->deltaX < 0.0 ? -1 : 0,
                             e->deltaY < 0.0 ? 1 : e->deltaY > 0.0 ? -1 : 0);
  return 1;
}

// every finger, and the first one is the mouse
EM_BOOL
web_display::handle_touch(int eventType, const EmscriptenTouchEvent* e, void* userData)
{
  for (int i = 0; i < e->numTouches; ++i) {
    const EmscriptenTouchPoint& t = e->touches[i];
    const int x = (int)(t.targetX * s_scale), y = (int)(t.targetY * s_scale);
    if (!t.isChanged) {
      continue;
    }
    if (eventType == EMSCRIPTEN_EVENT_TOUCHSTART) {
      input::touch::press((int)t.identifier, x, y);
    } else if (eventType == EMSCRIPTEN_EVENT_TOUCHMOVE) {
      input::touch::move((int)t.identifier, x, y);
    } else {
      input::touch::lift((int)t.identifier);
    }
  }
  if (e->numTouches > 0) {
    input::mouse::mx = (int)(e->touches[0].targetX * s_scale);
    input::mouse::my = (int)(e->touches[0].targetY * s_scale);
  }
  if (eventType == EMSCRIPTEN_EVENT_TOUCHSTART) {
    mouse_button(input::mouse::BUTTON_LEFT, true);
  } else if (eventType != EMSCRIPTEN_EVENT_TOUCHMOVE) {
    mouse_button(input::mouse::BUTTON_LEFT, false);
  }
  return 1;
}

// another page or window has the keyboard: no key stays down
EM_BOOL
web_display::handle_blur(int eventType, const EmscriptenFocusEvent* e, void* userData)
{
  input::keyboard::clear_pressed_map();
  input::touch::lift_all();
  return 0;
}

void
web_display::toggleFullscreen(const bool setfullscreen)
{
  if (!isFullscreen() && setfullscreen) {
    EmscriptenFullscreenStrategy s;
    s.scaleMode = EMSCRIPTEN_FULLSCREEN_SCALE_STRETCH;
    s.canvasResolutionScaleMode = EMSCRIPTEN_FULLSCREEN_CANVAS_SCALE_HIDEF;
    s.filteringMode = EMSCRIPTEN_FULLSCREEN_FILTERING_DEFAULT;
    s.canvasResizedCallback = web_display::handle_fullscreen_toggle;
    emscripten_request_fullscreen_strategy(m_displayElementId.cstr(), true, &s);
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
  // (a page can't move the mouse)
}

void
web_display::update()
{
  handle_canvas();
  tell_let_go();
  input::touch::next_frame();
  read_pads();
}

int
web_display::inputKeyToKeyCode(int inputKey)
{
  return -1;
}

int
web_display::keyCodeToInputKey(int inputKey)
{
  return web_display::keyCodeToInputKey_impl(inputKey);
}

math::vec2
web_display::getMousePos(bool norm)
{
  const float mx = (float)input::mouse::mx, my = (float)input::mouse::my;
  if (!norm) {
    return math::vec2(mx, my);
  }
  return math::vec2((mx / (float)m_width) * 2.0f - 1.0f,
                    (my / (float)m_height) * 2.0f - 1.0f);
}

// The browser's "standard" pads in the order input::joystick has them (SDL's):
// its buttons are numbered another way, and the triggers are buttons there.
void
web_display::read_pads()
{
  static const int STANDARD_BUTTONS[] = { 0, 1, 2, 3, 8, 16, 9, 10, 11, 4, 5, 12, 13, 14, 15 };
  if (emscripten_sample_gamepad_data() != EMSCRIPTEN_RESULT_SUCCESS) {
    return;
  }
  for (int i = 0; i < input::joystick::PAD_MAX; ++i) {
    input::joystick::pad_state& p = input::joystick::pads[i];
    EmscriptenGamepadEvent g;
    if (i >= emscripten_get_num_gamepads() ||
        emscripten_get_gamepad_status(i, &g) != EMSCRIPTEN_RESULT_SUCCESS ||
        !g.connected) {
      if (p.connected) {
        p = input::joystick::pad_state();
      }
      continue;
    }
    if (!p.connected) {
      p = input::joystick::pad_state();
      p.connected = true;
      p.standard = strcmp(g.mapping, "standard") == 0;
      strncpy(p.name, g.id, sizeof(p.name) - 1);
      strncpy(p.id, g.id, sizeof(p.id) - 1);
      mLOG(platf::log_type::NOTICE, "Controller %d: %s", i, p.name);
    }
    if (p.standard) {
      p.axes = 6;
      p.buttons = 15;
      for (int a = 0; a < 6; ++a) {
        p.axis[a] = a < 4 ? (float)g.axis[a] : (float)g.analogButton[a + 2];
        p.axis_known[a] = true;
      }
      for (int b = 0; b < p.buttons; ++b) {
        p.button[b] = g.digitalButton[STANDARD_BUTTONS[b]] != 0;
      }
      continue;
    }
    p.axes = g.numAxes < input::joystick::PAD_AXES ? g.numAxes : input::joystick::PAD_AXES;
    p.buttons = g.numButtons < input::joystick::PAD_BUTTONS ? g.numButtons : input::joystick::PAD_BUTTONS;
    for (int a = 0; a < p.axes; ++a) {
      p.axis[a] = (float)g.axis[a];
      p.axis_known[a] = p.axis_known[a] || g.axis[a] != 0.0;
    }
    for (int b = 0; b < p.buttons; ++b) {
      p.button[b] = g.digitalButton[b] != 0;
    }
  }
}

void
web_display::handle_canvas()
{
  // (the page may give the canvas another size without telling)
  on_canvas_resize();
}

void
web_display::on_canvas_resize()
{
  double w = 0.0, h = 0.0;
  emscripten_get_element_css_size(m_displayElementId.cstr(), &w, &h);

  s_scale = 1.0;
  if (input::touch::screen && h > 0.0 && h < LEAST_HEIGHT) {
    const double finest = emscripten_get_device_pixel_ratio();
    s_scale = LEAST_HEIGHT / h < finest ? LEAST_HEIGHT / h : finest;
    s_scale = s_scale < 1.0 ? 1.0 : s_scale;
  }
  uint32 nwdth = (uint32)(w * s_scale + 0.5);
  uint32 nhght = (uint32)(h * s_scale + 0.5);
  if (nwdth == 0 || nhght == 0) { // hidden
    return;
  }

  // (the canvas has a size of its own at first, also when the window's is the one asked for)
  int cw = 0, ch = 0;
  emscripten_get_canvas_element_size(m_displayElementId.cstr(), &cw, &ch);
  if (m_width != nwdth || m_height != nhght || cw != (int)nwdth || ch != (int)nhght) {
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
