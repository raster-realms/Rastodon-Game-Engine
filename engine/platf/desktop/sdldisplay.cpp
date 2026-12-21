#include <stdarg.h> //for variable length args
#include <stdio.h>
#include <string.h>
#include <time.h>

// display and gl
#include <GL/glew.h>

#include <engine/rend/helpers.h>

#include "../../rend_init.h"
#include "../../input.h"
#include "../../platf.h"
#include "../../settings.h"
#include "./sdldisplay.h"

static SDL_JoystickID s_padIds[input::joystick::PAD_MAX] = {};
static sdl_display_maker s_displayMaker = NULL;

void
set_sdl_display_maker(sdl_display_maker maker)
{
  s_displayMaker = maker;
}

sdl_display*
make_sdl_display(const int width, const int height, const structs::string& title)
{
  if (s_displayMaker != NULL) {
    return s_displayMaker(width, height, title);
  }
  return new sdl_display(width, height, title);
}

sdl_display::sdl_display(const int width,
                         const int height,
                         const structs::string& title)
  : display(width, height, title)
  , main_window_in_focus(false)
{
  for (int i = 0; i < input::joystick::PAD_MAX; ++i) {
    m_joysticks[i] = NULL;
  }
}

sdl_display::~sdl_display()
{
  for (int i = 0; i < input::joystick::PAD_MAX; ++i) {
    if (m_joysticks[i] != NULL) {
      close_pad(SDL_JoystickInstanceID(m_joysticks[i]));
    }
  }
  input::joystick::rumble = NULL;
  if (m_glContext != NULL) {
    SDL_GL_DeleteContext(m_glContext);
    m_glContext = NULL;
  }
  SDL_DestroyWindow(m_window);
  SDL_Quit();
}

// shakes the pad at a place, if it can
static bool
rumble_pad(int pad, float low, float high, int ms)
{
  if (pad < 0 || pad >= input::joystick::PAD_MAX ||
      !input::joystick::pads[pad].connected) {
    return false;
  }
  SDL_Joystick* joy = SDL_JoystickFromInstanceID(s_padIds[pad]);
  const float l = low < 0.0f ? 0.0f : low > 1.0f ? 1.0f : low;
  const float h = high < 0.0f ? 0.0f : high > 1.0f ? 1.0f : high;
  return joy != NULL && SDL_JoystickRumble(joy,
                                           (Uint16)(l * 65535.0f),
                                           (Uint16)(h * 65535.0f),
                                           (Uint32)(ms > 0 ? ms : 0)) == 0;
}

void
sdl_display::init() // TODO: needs to be bool
{
  SDL_Init(SDL_INIT_EVERYTHING);

  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);     // 256 color
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);   // 256 color
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);    // 256 color
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);   // 256 levels
  SDL_GL_SetAttribute(SDL_GL_BUFFER_SIZE, 32); // 8*4

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);

  // zbuffer
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); // double buffering
  // SDL_GL_SetAttribute(SDL_GL_SWAP_CONTROL, 0);
  // SDL_GL_SetAttribute(SDL_HINT_RENDER_OPENGL_SHADERS, 1);

  // set relative mouse mode
  // SDL_SetRelativeMouseMode(SDL_TRUE);

  m_window = SDL_CreateWindow(m_title.cstr(),
                              SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED,
                              m_width,
                              m_height,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE |
                                SDL_RENDERER_ACCELERATED);

  // configure sdl
  SDL_SetWindowResizable(m_window, SDL_TRUE);

  m_glContext = SDL_GL_CreateContext(m_window);

  // enable/disable vsync using this!!!
  // ENABLE/DISABLE frame LIMITING
  {
    // SDL_GL_SetSwapInterval(1);
  }

  GLenum status = glewInit();

  if (status != GLEW_OK) {
    mLOG_FATAL("Glew failed to initialize!");
  }

  engine_rend_init();

  // (joysticks: each comes with an event, the ones plugged in already too)
  input::joystick::rumble = rumble_pad;

  m_isClosed = false;

  rend::context_ifc* ctx = rend::context();
  ASSERT(ctx != NULL);
  ctx->set_depth_test(true);
  ctx->set_cull_face(true);
  ctx->set_cull_mode(rend::cull_mode::CULL_BACK);
  ctx->set_blend(true);
  ctx->set_blend_func(rend::blend_factor::BLEND_SRC_ALPHA,
                      rend::blend_factor::BLEND_ONE_MINUS_SRC_ALPHA);
  ctx->set_viewport(rend::viewport{ 0, 0, (int32)m_width, (int32)m_height });
}

void
sdl_display::begin_frame()
{
}

void
sdl_display::end_frame()
{
  SDL_GL_SwapWindow(m_window);
}

void  
sdl_display::toggleFullscreen(const bool isFullscreen)
{
    if (!isFullscreen) {
        SDL_SetWindowFullscreen(m_window, 0);
    }
    else {
        SDL_SetWindowFullscreen(m_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    }
}

void
sdl_display::clear(const float r, const float g, const float b, const float a)
{
  rend::context_ifc* ctx = rend::context();
  ctx->set_clear_color(82.0f / 256.0f, 82.0f / 256.0f, 82.0f / 256.0f, 1.0f);
  ctx->clear_color_and_depth();
}

void
sdl_display::setCursorPos(const int x, const int y)
{
  SDL_WarpMouseInWindow(this->m_window, x, y);
}
math::vec2
sdl_display::getMousePos(bool norm)
{
  // if(!main_window_in_focus) return math::vec2(0.0f, 0.0f);
  int mx_ = 0, my_ = 0;
  SDL_GetMouseState(&mx_, &my_);
  if (norm == false) {
    return math::vec2(mx_, my_);
  }
  return math::vec2((mx_ / (float)m_width) * 2.0 - 1.0,
                    (my_ / (float)m_height) * 2.0 - 1.0);
}

void
sdl_display::handle_keyboard(const SDL_Event& e)
{
  input::button_state keyState = (e.type == SDL_KEYDOWN)
                                   ? input::button_state::PRESSED
                                   : input::button_state::RELEASED;

  input::keyboard::trigger(
    (input::keyboard::key_code)sdl_display::keyCodeToInputKey(
      e.key.keysym.scancode),
    keyState,
    input::keyboard::mod_keys(SDL_GetModState()));
}

void
sdl_display::handle_joystick(const SDL_Event* e)
{
  static const int JOYSTICK_DEAD_ZONE = 8000;
  // motion on controller
  if (e->type == SDL_JOYAXISMOTION) {
    int xDir = 0, yDir = 0;
    if (e->jaxis.which == 0) {
      // X axis motion
      if (e->jaxis.axis == 0) {
        // left of dead zone
        if (e->jaxis.value < -JOYSTICK_DEAD_ZONE) {
          xDir = -1;
        }
        // right of dead zone
        else if (e->jaxis.value > JOYSTICK_DEAD_ZONE) {
          xDir = 1;
        } else {
          xDir = 0;
        }
        input::joystick::trigger(xDir, input::joystick::AXIS_H);
      } else if (e->jaxis.axis == 1) {
        // below of dead zone
        if (e->jaxis.value < -JOYSTICK_DEAD_ZONE) {
          yDir = -1;
        }
        // above of dead zone
        else if (e->jaxis.value > JOYSTICK_DEAD_ZONE) {
          yDir = 1;
        } else {
          yDir = 0;
        }
        input::joystick::trigger(yDir, input::joystick::AXIS_V);
      }
    }
  } else if (e->type == SDL_JOYBUTTONDOWN || e->type == SDL_JOYBUTTONUP) {
    const SDL_JoyButtonEvent& joyEvent = e->jbutton;
    input::joystick::trigger(
      (input::joystick::button_code)sdl_display::joyCodeToInputButton(
        joyEvent.button),
      (input::button_state)(e->type == SDL_JOYBUTTONDOWN));
  }
}

// a pad, wheel or stick was plugged in: it gets the first free place
void
sdl_display::open_pad(int device)
{
  int at = 0;
  while (at < input::joystick::PAD_MAX && m_joysticks[at] != NULL) {
    ++at;
  }
  if (at >= input::joystick::PAD_MAX) {
    return;
  }
  SDL_Joystick* joy = NULL;
  const bool standard = SDL_IsGameController(device) == SDL_TRUE;
  if (standard) {
    SDL_GameController* pad = SDL_GameControllerOpen(device);
    joy = pad != NULL ? SDL_GameControllerGetJoystick(pad) : NULL;
  } else {
    joy = SDL_JoystickOpen(device);
  }
  if (joy == NULL) {
    mLOG(platf::log_type::WARNING,
         "Unable to open game controller! SDL Error: %s\n",
         SDL_GetError());
    return;
  }
  const SDL_JoystickID id = SDL_JoystickInstanceID(joy);
  for (int i = 0; i < input::joystick::PAD_MAX; ++i) {
    if (m_joysticks[i] != NULL && s_padIds[i] == id) { // (told of twice)
      if (standard) {
        SDL_GameControllerClose(SDL_GameControllerFromInstanceID(id));
      } else {
        SDL_JoystickClose(joy);
      }
      return;
    }
  }
  m_joysticks[at] = joy;
  s_padIds[at] = id;
  input::joystick::pad_state& p = input::joystick::pads[at];
  p = input::joystick::pad_state();
  p.connected = true;
  p.standard = standard;
  const char* name = SDL_JoystickName(joy);
  strncpy(p.name, name != NULL ? name : "Controller", sizeof(p.name) - 1);
  SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(joy), p.id, sizeof(p.id));
  const int buttons = SDL_JoystickNumButtons(joy) + 4 * SDL_JoystickNumHats(joy);
  p.axes = standard ? (int)SDL_CONTROLLER_AXIS_MAX : SDL_JoystickNumAxes(joy);
  p.buttons = standard ? (int)SDL_CONTROLLER_BUTTON_MAX : buttons;
  p.axes = p.axes < input::joystick::PAD_AXES ? p.axes : input::joystick::PAD_AXES;
  p.buttons = p.buttons < input::joystick::PAD_BUTTONS ? p.buttons : input::joystick::PAD_BUTTONS;
  mLOG(platf::log_type::NOTICE,
       "Controller %d: %s, %d axes, %d buttons%s",
       at,
       p.name,
       p.axes,
       p.buttons,
       standard ? "" : " (its own numbering)");
}

void
sdl_display::close_pad(SDL_JoystickID id)
{
  for (int i = 0; i < input::joystick::PAD_MAX; ++i) {
    if (m_joysticks[i] == NULL || s_padIds[i] != id) {
      continue;
    }
    if (input::joystick::pads[i].standard) {
      SDL_GameControllerClose(SDL_GameControllerFromInstanceID(id));
    } else {
      SDL_JoystickClose(m_joysticks[i]);
    }
    m_joysticks[i] = NULL;
    input::joystick::pads[i] = input::joystick::pad_state();
  }
}

// where every axis and button is now
void
sdl_display::read_pads()
{
  for (int i = 0; i < input::joystick::PAD_MAX; ++i) {
    SDL_Joystick* joy = m_joysticks[i];
    if (joy == NULL) {
      continue;
    }
    input::joystick::pad_state& p = input::joystick::pads[i];
    if (p.standard) {
      SDL_GameController* pad = SDL_GameControllerFromInstanceID(s_padIds[i]);
      for (int a = 0; a < p.axes; ++a) {
        const float v = (float)SDL_GameControllerGetAxis(pad, (SDL_GameControllerAxis)a) / 32767.0f;
        p.axis[a] = v < -1.0f ? -1.0f : v;
        p.axis_known[a] = true;
      }
      for (int b = 0; b < p.buttons; ++b) {
        p.button[b] = SDL_GameControllerGetButton(pad, (SDL_GameControllerButton)b) != 0;
      }
      continue;
    }
    for (int a = 0; a < p.axes; ++a) {
      Sint16 first = 0;
      const float v = (float)SDL_JoystickGetAxis(joy, a) / 32767.0f;
      p.axis[a] = v < -1.0f ? -1.0f : v;
      p.axis_known[a] = SDL_JoystickGetAxisInitialState(joy, a, &first) == SDL_TRUE;
    }
    const int own = SDL_JoystickNumButtons(joy);
    for (int b = 0; b < p.buttons; ++b) {
      p.button[b] = b < own ? SDL_JoystickGetButton(joy, b) != 0
                            : (SDL_JoystickGetHat(joy, (b - own) / 4) & (1 << ((b - own) % 4))) != 0;
    }
  }
}

void
sdl_display::update()
{
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (global_settings != NULL && global_settings->process_sdl_event != NULL) {
      global_settings->process_sdl_event(&e);
    }
    handle_event(e);
  }
  read_pads();
}

void
sdl_display::handle_event(const SDL_Event& e)
{
  // event handling
  switch (e.type) {
    // keyboard events
    case SDL_KEYDOWN:
    case SDL_KEYUP: {
      handle_keyboard(e);
    } break;

    case SDL_MOUSEMOTION: {
      if (e.motion.which == SDL_TOUCH_MOUSEID) {
        break;
      }
      input::mouse::mx = e.motion.x;
      input::mouse::my = e.motion.y;
    } break;
    case SDL_MOUSEBUTTONUP:
    case SDL_MOUSEBUTTONDOWN: {
      if (e.button.which == SDL_TOUCH_MOUSEID) {
        break;
      }
      input::mouse::mx = e.button.x;
      input::mouse::my = e.button.y;
      input::button_state act__ = e.type == SDL_MOUSEBUTTONDOWN
                                    ? input::button_state::PRESSED
                                    : input::button_state::RELEASED;

      input::mouse::button_code id__ =
        (e.button.button == SDL_BUTTON_LEFT)     ? input::mouse::BUTTON_LEFT
        : (e.button.button == SDL_BUTTON_MIDDLE) ? input::mouse::BUTTON_MIDDLE
                                                 : input::mouse::BUTTON_RIGHT;

      input::mouse::triggerbutton(id__, act__);
    } break;
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP: {
      input::mouse::mx = (int)(e.tfinger.x * (float)m_width);
      input::mouse::my = (int)(e.tfinger.y * (float)m_height);
      if (e.type == SDL_FINGERDOWN) {
        input::mouse::triggerbutton(input::mouse::BUTTON_LEFT,
                                    input::button_state::PRESSED);
      } else if (e.type == SDL_FINGERUP) {
        input::mouse::triggerbutton(input::mouse::BUTTON_LEFT,
                                    input::button_state::RELEASED);
      }
    } break;
    case SDL_MOUSEWHEEL: {
      input::mouse::triggerwheel(e.wheel.x, e.wheel.y);
    } break;

    // joystick events
    case SDL_JOYDEVICEADDED: {
      open_pad(e.jdevice.which);
    } break;
    case SDL_JOYDEVICEREMOVED: {
      close_pad(e.jdevice.which);
    } break;
    case SDL_JOYAXISMOTION:
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP: {
      handle_joystick(&e);
    } break;

    // window events
    case SDL_WINDOWEVENT: {
      handle_window(&e);
    } break;

    // special
    case SDL_QUIT:
      m_isClosed = true;
      break;

    default:
      break;
  }
}

void
sdl_display::handle_window(const SDL_Event* e)
{
  ASSERT(e->type == SDL_WINDOWEVENT);

  switch (e->window.event) {
    case SDL_WINDOWEVENT_SHOWN:
      mLOG(platf::log_type::NOTICE, "Window %d shown", e->window.windowID);
      break;
    case SDL_WINDOWEVENT_HIDDEN:
      mLOG(platf::log_type::NOTICE, "Window %d hidden", e->window.windowID);
      break;
    case SDL_WINDOWEVENT_EXPOSED:
      mLOG(platf::log_type::NOTICE, "Window %d exposed", e->window.windowID);
      break;
    case SDL_WINDOWEVENT_MOVED:
      mLOG(platf::log_type::NOTICE,
           "Window %d moved to %d,%d",
           e->window.windowID,
           e->window.data1,
           e->window.data2);
      break;
    // case SDL_WINDOWEVENT_RESIZED:
    case SDL_WINDOWEVENT_SIZE_CHANGED: {
      int32 nwdth = 0; //(uint32)e->window.data1;
      int32 nhght = 0; //(uint32)e->window.data2;
      SDL_GetWindowSize(m_window,
                        &nwdth,
                        &nhght); // always take coords from main window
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
    } break;
    case SDL_WINDOWEVENT_MINIMIZED:
      mLOG(platf::log_type::NOTICE, "Window %d minimized", e->window.windowID);
      break;
    case SDL_WINDOWEVENT_MAXIMIZED:
      mLOG(platf::log_type::NOTICE, "Window %d maximized", e->window.windowID);
      break;
    case SDL_WINDOWEVENT_RESTORED:
      mLOG(platf::log_type::NOTICE, "Window %d restored", e->window.windowID);
      break;
    case SDL_WINDOWEVENT_ENTER:
      mLOG(
        platf::log_type::NOTICE, "Mouse entered window %d", e->window.windowID);
      break;
    case SDL_WINDOWEVENT_LEAVE:
      mLOG(platf::log_type::NOTICE, "Mouse left window %d", e->window.windowID);
      break;
    case SDL_WINDOWEVENT_FOCUS_GAINED:
      mLOG(platf::log_type::NOTICE,
           "Window %d gained keyboard focus",
           e->window.windowID);
      main_window_in_focus = true;
      break;
    case SDL_WINDOWEVENT_FOCUS_LOST:
      mLOG(platf::log_type::NOTICE,
           "Window %d lost keyboard focus",
           e->window.windowID);
      main_window_in_focus = false;
      break;
    case SDL_WINDOWEVENT_CLOSE:
      mLOG(platf::log_type::NOTICE, "Window %d closed", e->window.windowID);
      break;

#if SDL_VERSION_ATLEAST(2, 0, 5)
    case SDL_WINDOWEVENT_TAKE_FOCUS:
      mLOG(platf::log_type::NOTICE,
           "Window %d is offered a focus",
           e->window.windowID);
      break;
    case SDL_WINDOWEVENT_HIT_TEST:
      mLOG(platf::log_type::NOTICE,
           "Window %d has a special hit test",
           e->window.windowID);
      break;
#endif

    default:
      mLOG(platf::log_type::NOTICE,
           "Window %d got unknown event %d",
           e->window.windowID,
           e->window.event);
      break;
  }
}

#include "./sdldisplay_keycodes_impl.h"