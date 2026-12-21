#ifndef GAME_SDLDISPLAY_H_
#define GAME_SDLDISPLAY_H_

#include "../../platf.h"
#include "../../math.h"
#include "../../input/joystick.h"

//sdl
#include <SDL2/SDL.h>
#include <SDL2/SDL_gamecontroller.h>


//display
class sdl_display: public platf::display
{
public:
  sdl_display(const int width, const int height, const structs::string& title);
  virtual ~sdl_display();
  virtual void clear(const float r, const float g, const float b, const float a);
  virtual void toggleFullscreen(const bool isFullscreen);
  virtual void begin_frame();
  virtual void end_frame();
  //bool isClosed();
  virtual void init();
  virtual void update();

  void handle_event(const SDL_Event& e);

  void handle_keyboard(const SDL_Event& e);
  void handle_joystick(const SDL_Event* e);
  virtual void handle_window(const SDL_Event* e);
  
  virtual void setCursorPos(const int x, const int y);
  virtual math::vec2 getMousePos(bool norm= true);
  
  virtual int keyCodeToInputKey(int keyCode);
  virtual int inputKeyToKeyCode(int inputKey);

  static int joyCodeToInputButton(int code);

  SDL_Window* m_window;

protected:
  //sdl stuff
  bool rendered_frame= false;

  bool main_window_in_focus;

  SDL_GLContext m_glContext;

  // what is plugged in, at the places of input::joystick::pads
  void open_pad(int device);
  void close_pad(SDL_JoystickID id);
  void read_pads();
  SDL_Joystick* m_joysticks[input::joystick::PAD_MAX];
};

// Another kind of window, from outside the engine: make_sdl_display makes one
// of those once a maker is set, else a plain sdl_display.
typedef sdl_display* (*sdl_display_maker)(const int width,
                                          const int height,
                                          const structs::string& title);
void
set_sdl_display_maker(sdl_display_maker maker);
sdl_display*
make_sdl_display(const int width, const int height, const structs::string& title);

#endif
