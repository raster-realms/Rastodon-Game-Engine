#include "./androiddisplay.h"
#include "./android_audio.h"
#include "./android_files.h"

#include <engine/input.h>
#include <engine/rend/helpers.h>
#include <engine/rend_init.h>

#include <GL/glew.h>

#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android/window.h>
#include <android_native_app_glue.h>
#include <jni.h>

#include <math.h>
#include <mutex>
#include <string.h>
#include <string>
#include <time.h>
#include <unistd.h>
#include <vector>

// the program's main, renamed by its build; it has one of the two
__attribute__((weak)) int rastodon_android_main(int argc, char** argv);
__attribute__((weak)) int rastodon_android_main();

android_display* android_display::active_display = NULL;

namespace {

android_app* s_app = NULL;
bool s_resumed = false;
bool s_resized = false;

// The picture is at most this high, and shown over the whole screen: a phone's
// own pixels are far more than its GPU can shade.
const int PICTURE_HEIGHT = 720;
double s_scale = 1.0; // the picture's pixels for one of the screen's

// a key, a pad's stick or fingers, as the system told it
struct heard
{
  enum kinds { KEY, STICK, TOUCH };
  static const int FINGERS = 10;
  kinds kind;
  int32_t device, action, key;
  bool pad, repeated;
  float axis[8]; // left stick, right stick, triggers, the cross
  int fingers;
  int32_t finger[FINGERS];
  float x[FINGERS], y[FINGERS];
};

// The game looks at keys and buttons once a frame: one that goes down and up
// again before that stays down for a frame.
struct held
{
  bool fresh;  // went down since the last frame
  bool let_go; // and up again: to be told at a later frame
};
held s_keys[input::keyboard::KEY_SIZE] = {};
held s_buttons[input::mouse::BUTTON_SIZE] = {};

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

void
tell_let_go()
{
  for (int k = 0; k < input::keyboard::KEY_SIZE; ++k) {
    if (frame_passed(s_keys[k])) {
      input::keyboard::trigger((input::keyboard::key_code)k, input::button_state::RELEASED, input::keyboard::modstate);
    }
  }
  for (int b = 0; b < input::mouse::BUTTON_SIZE; ++b) {
    if (frame_passed(s_buttons[b])) {
      input::mouse::triggerbutton((input::mouse::button_code)b, input::button_state::RELEASED);
    }
  }
}

void
mouse_button(input::mouse::button_code button, bool down)
{
  if (change(s_buttons[button], down)) {
    input::mouse::triggerbutton(button, down ? input::button_state::PRESSED : input::button_state::RELEASED);
  }
}

void
let_all_go()
{
  input::keyboard::clear_pressed_map();
  input::touch::lift_all();
  mouse_button(input::mouse::BUTTON_LEFT, false);
}

// GAMEPADS
int32_t s_pad_devices[input::joystick::PAD_MAX] = {};

// the pad of a device, a free place the first time; NULL: all are taken
input::joystick::pad_state*
pad_of(int32_t device)
{
  for (int i = 0; i < input::joystick::PAD_MAX; ++i) {
    if (input::joystick::pads[i].connected && s_pad_devices[i] == device) {
      return &input::joystick::pads[i];
    }
  }
  for (int i = 0; i < input::joystick::PAD_MAX; ++i) {
    input::joystick::pad_state& p = input::joystick::pads[i];
    if (!p.connected) {
      p = input::joystick::pad_state();
      p.connected = p.standard = true;
      p.axes = 6;
      p.buttons = 15;
      for (int a = 0; a < p.axes; ++a) {
        p.axis_known[a] = true;
      }
      snprintf(p.name, sizeof(p.name), "Controller %d", i + 1);
      snprintf(p.id, sizeof(p.id), "android");
      s_pad_devices[i] = device;
      return &p;
    }
  }
  return NULL;
}

// in the order input::joystick has them (SDL's); -1: not a pad's button
int
pad_button(int32_t key)
{
  switch (key) {
    case AKEYCODE_BUTTON_A: return 0;
    case AKEYCODE_BUTTON_B: return 1;
    case AKEYCODE_BUTTON_X: return 2;
    case AKEYCODE_BUTTON_Y: return 3;
    case AKEYCODE_BUTTON_SELECT: return 4;
    case AKEYCODE_BUTTON_MODE: return 5;
    case AKEYCODE_BUTTON_START: return 6;
    case AKEYCODE_BUTTON_THUMBL: return 7;
    case AKEYCODE_BUTTON_THUMBR: return 8;
    case AKEYCODE_BUTTON_L1: return 9;
    case AKEYCODE_BUTTON_R1: return 10;
    case AKEYCODE_DPAD_UP: return 11;
    case AKEYCODE_DPAD_DOWN: return 12;
    case AKEYCODE_DPAD_LEFT: return 13;
    case AKEYCODE_DPAD_RIGHT: return 14;
  }
  return -1;
}

void
on_stick(const heard& e)
{
  input::joystick::pad_state* p = pad_of(e.device);
  if (p == NULL) {
    return;
  }
  for (int a = 0; a < 6; ++a) {
    p->axis[a] = e.axis[a];
  }
  p->button[11] = e.axis[7] < -0.5f;
  p->button[12] = e.axis[7] > 0.5f;
  p->button[13] = e.axis[6] < -0.5f;
  p->button[14] = e.axis[6] > 0.5f;
}

// KEYS
int
key_of(int32_t key)
{
  if (key >= AKEYCODE_A && key <= AKEYCODE_Z) {
    return input::keyboard::KEY_A + (key - AKEYCODE_A);
  }
  if (key >= AKEYCODE_0 && key <= AKEYCODE_9) {
    return input::keyboard::KEY_0 + (key - AKEYCODE_0);
  }
  switch (key) {
    case AKEYCODE_BACK: // (the phone's own back is the way out of a menu)
    case AKEYCODE_ESCAPE: return input::keyboard::KEY_ESCAPE;
    case AKEYCODE_ENTER:
    case AKEYCODE_NUMPAD_ENTER:
    case AKEYCODE_DPAD_CENTER: return input::keyboard::KEY_ENTER;
    case AKEYCODE_SPACE: return input::keyboard::KEY_SPACE;
    case AKEYCODE_TAB: return input::keyboard::KEY_TAB;
    case AKEYCODE_DEL:
    case AKEYCODE_FORWARD_DEL: return input::keyboard::KEY_DELETE;
    case AKEYCODE_DPAD_UP: return input::keyboard::KEY_UP;
    case AKEYCODE_DPAD_DOWN: return input::keyboard::KEY_DOWN;
    case AKEYCODE_DPAD_LEFT: return input::keyboard::KEY_LEFT;
    case AKEYCODE_DPAD_RIGHT: return input::keyboard::KEY_RIGHT;
    case AKEYCODE_SHIFT_LEFT:
    case AKEYCODE_SHIFT_RIGHT: return input::keyboard::KEY_SHIFT;
    case AKEYCODE_CTRL_LEFT:
    case AKEYCODE_CTRL_RIGHT: return input::keyboard::KEY_CTRL;
    case AKEYCODE_ALT_LEFT:
    case AKEYCODE_ALT_RIGHT: return input::keyboard::KEY_ALT;
  }
  return input::keyboard::KEY_NONE;
}

void
on_key(const heard& e)
{
  const bool down = e.action == AKEY_EVENT_ACTION_DOWN;
  if (e.pad) {
    const int b = pad_button(e.key);
    input::joystick::pad_state* p = b >= 0 ? pad_of(e.device) : NULL;
    if (p != NULL) {
      p->button[b] = down;
      return;
    }
  }
  const int code = key_of(e.key);
  if (code != input::keyboard::KEY_NONE && change(s_keys[code], down)) {
    input::keyboard::trigger((input::keyboard::key_code)code,
                             down ? input::button_state::PRESSED : input::button_state::RELEASED,
                             input::keyboard::modstate);
  }
}

// every finger, and the first one is the mouse
void
on_touch(const heard& e)
{
  const int which = (e.action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
  const auto x = [&](int i) { return (int)(e.x[i] * s_scale); };
  const auto y = [&](int i) { return (int)(e.y[i] * s_scale); };
  if (which >= e.fingers) {
    return;
  }
  input::mouse::mx = x(0);
  input::mouse::my = y(0);
  switch (e.action & AMOTION_EVENT_ACTION_MASK) {
    case AMOTION_EVENT_ACTION_DOWN:
      mouse_button(input::mouse::BUTTON_LEFT, true);
      // fall through
    case AMOTION_EVENT_ACTION_POINTER_DOWN:
      input::touch::press(e.finger[which], x(which), y(which));
      break;
    case AMOTION_EVENT_ACTION_MOVE:
      for (int i = 0; i < e.fingers; ++i) {
        input::touch::move(e.finger[i], x(i), y(i));
      }
      break;
    case AMOTION_EVENT_ACTION_POINTER_UP:
      input::touch::lift(e.finger[which]);
      break;
    case AMOTION_EVENT_ACTION_UP:
      input::touch::lift(e.finger[which]);
      mouse_button(input::mouse::BUTTON_LEFT, false);
      break;
    case AMOTION_EVENT_ACTION_CANCEL:
      input::touch::lift_all();
      mouse_button(input::mouse::BUTTON_LEFT, false);
      break;
  }
}

// WHAT IS HEARD
// The activity's own thread takes the events at once and keeps them for the next
// frame: the system calls a program that leaves them for five seconds hung, and
// loading a track takes longer.
std::mutex s_heard_lock;
std::vector<heard> s_heard;

// is it one for the game (the others are the system's: the volume ..)
bool
hear(const AInputEvent* event, heard& e)
{
  e = heard();
  e.device = AInputEvent_getDeviceId(event);
  const int32_t source = AInputEvent_getSource(event);
  if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY) {
    e.kind = heard::KEY;
    e.key = AKeyEvent_getKeyCode(event);
    e.action = AKeyEvent_getAction(event);
    e.pad = (source & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD ||
            (e.key >= AKEYCODE_BUTTON_A && e.key <= AKEYCODE_BUTTON_MODE);
    e.repeated = AKeyEvent_getRepeatCount(event) > 0;
    return (e.action == AKEY_EVENT_ACTION_DOWN || e.action == AKEY_EVENT_ACTION_UP) &&
           ((e.pad && pad_button(e.key) >= 0) || key_of(e.key) != input::keyboard::KEY_NONE);
  }
  e.action = AMotionEvent_getAction(event);
  if ((source & AINPUT_SOURCE_CLASS_MASK) == AINPUT_SOURCE_CLASS_JOYSTICK) {
    e.kind = heard::STICK;
    const auto axis = [&](int a) { return AMotionEvent_getAxisValue(event, a, 0); };
    e.axis[0] = axis(AMOTION_EVENT_AXIS_X);
    e.axis[1] = axis(AMOTION_EVENT_AXIS_Y);
    e.axis[2] = axis(AMOTION_EVENT_AXIS_Z);
    e.axis[3] = axis(AMOTION_EVENT_AXIS_RZ);
    // (a trigger is told as one of two)
    e.axis[4] = fmaxf(axis(AMOTION_EVENT_AXIS_LTRIGGER), axis(AMOTION_EVENT_AXIS_BRAKE));
    e.axis[5] = fmaxf(axis(AMOTION_EVENT_AXIS_RTRIGGER), axis(AMOTION_EVENT_AXIS_GAS));
    e.axis[6] = axis(AMOTION_EVENT_AXIS_HAT_X);
    e.axis[7] = axis(AMOTION_EVENT_AXIS_HAT_Y);
    return true;
  }
  if ((source & AINPUT_SOURCE_CLASS_POINTER) == 0) {
    return false;
  }
  e.kind = heard::TOUCH;
  for (size_t i = 0; i < AMotionEvent_getPointerCount(event) && e.fingers < heard::FINGERS; ++i, ++e.fingers) {
    e.finger[e.fingers] = AMotionEvent_getPointerId(event, i);
    e.x[e.fingers] = AMotionEvent_getX(event, i);
    e.y[e.fingers] = AMotionEvent_getY(event, i);
  }
  return true;
}

int
hear_queue(int, int, void* data)
{
  AInputQueue* queue = (AInputQueue*)data;
  AInputEvent* event = NULL;
  while (AInputQueue_getEvent(queue, &event) >= 0) {
    if (AInputQueue_preDispatchEvent(queue, event)) {
      continue;
    }
    heard e;
    const bool ours = hear(event, e);
    if (ours && !e.repeated) {
      std::lock_guard<std::mutex> lock(s_heard_lock);
      const bool moved = e.kind == heard::TOUCH && e.action == AMOTION_EVENT_ACTION_MOVE && !s_heard.empty() &&
                         s_heard.back().kind == heard::TOUCH && s_heard.back().action == AMOTION_EVENT_ACTION_MOVE;
      if (moved) {
        s_heard.back() = e; // (where the fingers are now is enough)
      } else {
        s_heard.push_back(e);
      }
    }
    AInputQueue_finishEvent(queue, event, ours ? 1 : 0);
  }
  return 1; // (and go on hearing)
}

// what was heard since the last frame; after a long wait (a track was loaded) it
// was not meant for what is on the screen now, and is forgotten
void
take_heard()
{
  static double last = 0.0;
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  const double now = (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
  const bool waited = now - last > 1.0;
  last = now;

  std::vector<heard> all;
  {
    std::lock_guard<std::mutex> lock(s_heard_lock);
    all.swap(s_heard);
  }
  if (waited) {
    if (!all.empty()) {
      let_all_go();
    }
    return;
  }
  for (const heard& e : all) {
    switch (e.kind) {
      case heard::KEY: on_key(e); break;
      case heard::STICK: on_stick(e); break;
      case heard::TOUCH: on_touch(e); break;
    }
  }
}

// The system's bars are hidden, and come over the game for a moment when swiped
// in. Only the activity's own thread may ask for it: where the focus is told.
void (*s_focus_changed)(ANativeActivity*, int) = NULL;

void
hide_bars(ANativeActivity* activity, int focus)
{
  if (focus) {
    JNIEnv* env = activity->env;
    jobject window = env->CallObjectMethod(
      activity->clazz, env->GetMethodID(env->GetObjectClass(activity->clazz), "getWindow", "()Landroid/view/Window;"));
    jobject view = env->CallObjectMethod(
      window, env->GetMethodID(env->GetObjectClass(window), "getDecorView", "()Landroid/view/View;"));
    // LAYOUT_STABLE | LAYOUT_HIDE_NAVIGATION | LAYOUT_FULLSCREEN | HIDE_NAVIGATION | FULLSCREEN | IMMERSIVE_STICKY
    env->CallVoidMethod(view, env->GetMethodID(env->GetObjectClass(view), "setSystemUiVisibility", "(I)V"), 0x1706);
    if (env->ExceptionCheck()) {
      env->ExceptionClear();
    }
  }
  if (s_focus_changed != NULL) {
    s_focus_changed(activity, focus);
  }
}

} // namespace

// THE ACTIVITY
// The system calls this first, on the activity's own thread; the glue (whose
// function is renamed, see CMakeLists.txt) then calls android_main on another.
extern "C" void rastodon_glue_on_create(ANativeActivity* activity, void* saved, size_t size);

extern "C" JNIEXPORT void
ANativeActivity_onCreate(ANativeActivity* activity, void* saved, size_t size)
{
  rastodon_glue_on_create(activity, saved, size);
  s_focus_changed = activity->callbacks->onWindowFocusChanged;
  activity->callbacks->onWindowFocusChanged = hide_bars;
  activity->callbacks->onInputQueueCreated = [](ANativeActivity*, AInputQueue* queue) {
    AInputQueue_attachLooper(queue, ALooper_forThread(), ALOOPER_POLL_CALLBACK, hear_queue, queue);
  };
  activity->callbacks->onInputQueueDestroyed = [](ANativeActivity*, AInputQueue* queue) { AInputQueue_detachLooper(queue); };
}

void
android_main(android_app* app)
{
  s_app = app;
  app->onAppCmd = [](android_app* a, int32_t command) { android_display::on_command(a, command); };
  ANativeActivity_setWindowFlags(app->activity, AWINDOW_FLAG_KEEP_SCREEN_ON | AWINDOW_FLAG_FULLSCREEN, 0);
  const char* shared = app->activity->externalDataPath;
  const std::string test = shared != NULL ? std::string(shared) + "/test" : std::string();
  android_files_init(app->activity->assetManager, app->activity->internalDataPath, shared != NULL ? test.c_str() : NULL);

  char name[] = "game";
  char* args[] = { name, NULL };
  int (*const main_with_args)(int, char**) = rastodon_android_main;
  int (*const main_without)() = rastodon_android_main;
  if (main_with_args != NULL) {
    main_with_args(1, args);
  } else if (main_without != NULL) {
    main_without();
  }

  // (a program starts from nothing: its process ends with it)
  ANativeActivity_finish(app->activity);
  while (!app->destroyRequested) {
    android_poll_source* source = NULL;
    if (ALooper_pollOnce(1000, NULL, NULL, (void**)&source) == ALOOPER_POLL_TIMEOUT) {
      break;
    }
    if (source != NULL) {
      source->process(app, source);
    }
  }
  _exit(0);
}

void
android_display::on_command(android_app* app, int command)
{
  switch (command) {
    case APP_CMD_INIT_WINDOW:
      if (active_display != NULL) {
        active_display->open_surface();
      }
      break;
    case APP_CMD_TERM_WINDOW:
      if (active_display != NULL) {
        active_display->close_surface();
      }
      break;
    case APP_CMD_WINDOW_RESIZED:
    case APP_CMD_CONFIG_CHANGED:
      s_resized = true;
      break;
    case APP_CMD_RESUME:
      s_resumed = true;
      android_audio_hold(false);
      break;
    case APP_CMD_PAUSE:
      s_resumed = false;
      android_audio_hold(true);
      let_all_go();
      break;
    case APP_CMD_LOST_FOCUS:
      let_all_go();
      break;
  }
}

// THE WINDOW
platf::display*
platf::make_display(const int width, const int height, const structs::string& title)
{
  return new android_display(width, height, title);
}

android_display::android_display(const int width, const int height, const structs::string& title)
  : display(width, height, title)
  , m_egl(EGL_NO_DISPLAY)
  , m_config(NULL)
  , m_context(EGL_NO_CONTEXT)
  , m_surface(EGL_NO_SURFACE)
{
}

android_display::~android_display()
{
  close_surface();
  if (m_context != EGL_NO_CONTEXT) {
    eglDestroyContext(m_egl, m_context);
    eglTerminate(m_egl);
  }
  if (active_display == this) {
    active_display = NULL;
  }
}

void
android_display::init()
{
  m_egl = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  eglInitialize(m_egl, NULL, NULL);
  const EGLint wanted[] = { EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                            EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_NONE };
  EGLint count = 0;
  eglChooseConfig(m_egl, wanted, &m_config, 1, &count);
  for (int minor = 2; minor >= 0 && count > 0 && m_context == EGL_NO_CONTEXT; --minor) {
    const EGLint version[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, minor, EGL_NONE };
    m_context = eglCreateContext(m_egl, m_config, EGL_NO_CONTEXT, version);
  }
  if (m_context == EGL_NO_CONTEXT) {
    mLOG(platf::log_type::FATAL, "This device has no OpenGL ES 3!");
    return;
  }
  active_display = this;
  m_isClosed = false;
  hear_system(); // (until there is a window)
  if (m_surface == EGL_NO_SURFACE) {
    return;
  }

  engine_rend_init();
  platf::printgl();
  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);
  ctx->set_depth_test(true);
  ctx->set_cull_face(true);
  ctx->set_cull_mode(rend::cull_mode::CULL_BACK);
  ctx->set_blend(true);
  ctx->set_blend_func(rend::blend_factor::BLEND_SRC_ALPHA, rend::blend_factor::BLEND_ONE_MINUS_SRC_ALPHA);
  ctx->set_viewport(rend::viewport{ 0, 0, (int32)m_width, (int32)m_height });
  input::touch::screen = true;
}

void
android_display::open_surface()
{
  close_surface();
  ANativeWindow* window = s_app->window;
  if (window == NULL || m_context == EGL_NO_CONTEXT) {
    return;
  }
  EGLint format = 0;
  eglGetConfigAttrib(m_egl, m_config, EGL_NATIVE_VISUAL_ID, &format);
  ANativeWindow_setBuffersGeometry(window, 0, 0, format); // (its own size, to ask for it)
  const int w = ANativeWindow_getWidth(window), h = ANativeWindow_getHeight(window);
  s_scale = h > PICTURE_HEIGHT ? (double)PICTURE_HEIGHT / (double)h : 1.0;
  const uint32 width = (uint32)(w * s_scale + 0.5), height = (uint32)(h * s_scale + 0.5);
  ANativeWindow_setBuffersGeometry(window, (int32_t)width, (int32_t)height, format);
  m_surface = eglCreateWindowSurface(m_egl, m_config, window, NULL);
  if (m_surface == EGL_NO_SURFACE || !eglMakeCurrent(m_egl, m_surface, m_surface, m_context)) {
    mLOG(platf::log_type::FATAL, "No surface on the window: %x", eglGetError());
    return;
  }
  eglSwapInterval(m_egl, 1);
  s_resized = false;
  mLOG(platf::log_type::NOTICE, "Screen %d x %d, picture %d x %d", w, h, (int)width, (int)height);
  if (m_width != width || m_height != height) {
    m_width = width;
    m_height = height;
    if (rend::context() != NULL) {
      rend::context()->set_viewport(rend::viewport{ 0, 0, (int32)width, (int32)height });
    }
    for (uint32 i = 0; i < __receivers.size(); ++i) {
      if (__receivers[i] != NULL) {
        __receivers[i]->on_window_resize(width, height);
      }
    }
  }
}

void
android_display::close_surface()
{
  if (m_surface != EGL_NO_SURFACE) {
    eglMakeCurrent(m_egl, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(m_egl, m_surface);
    m_surface = EGL_NO_SURFACE;
  }
}

void
android_display::hear_system()
{
  for (;;) {
    const bool shown = s_resumed && m_surface != EGL_NO_SURFACE;
    android_poll_source* source = NULL;
    const int got = ALooper_pollOnce(shown ? 0 : -1, NULL, NULL, (void**)&source);
    if (source != NULL) {
      source->process(s_app, source);
    }
    if (s_app->destroyRequested) {
      m_isClosed = true;
      return;
    }
    if (shown && got == ALOOPER_POLL_TIMEOUT) {
      return;
    }
  }
}

void
android_display::begin_frame()
{
}

void
android_display::end_frame()
{
  if (m_surface != EGL_NO_SURFACE) {
    eglSwapBuffers(m_egl, m_surface);
  }
}

void
android_display::update()
{
  tell_let_go();
  input::touch::next_frame();
  hear_system();
  take_heard();
  // (turned over, folded out ..: another size)
  if (s_resized && m_surface != EGL_NO_SURFACE) {
    open_surface();
  }
}

void
android_display::clear(const float r, const float g, const float b, const float a)
{
  rend::context()->set_clear_color(r, g, b, a);
  rend::context()->clear_color_and_depth();
}

void
android_display::setCursorPos(const int x, const int y)
{
}

bool
android_display::isFullscreen()
{
  return true;
}

void
android_display::toggleFullscreen(const bool setfullscreen)
{
}

int
android_display::keyCodeToInputKey(int keyCode)
{
  return key_of(keyCode);
}

int
android_display::inputKeyToKeyCode(int inputKey)
{
  return -1;
}

math::vec2
android_display::getMousePos(bool norm)
{
  const float mx = (float)input::mouse::mx, my = (float)input::mouse::my;
  if (!norm) {
    return math::vec2(mx, my);
  }
  return math::vec2((mx / (float)m_width) * 2.0f - 1.0f, (my / (float)m_height) * 2.0f - 1.0f);
}
