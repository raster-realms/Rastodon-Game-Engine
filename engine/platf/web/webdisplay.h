#ifndef GAME_WEBDISPLAY_H_
#define GAME_WEBDISPLAY_H_

#include "../../platf.h"

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>


//display
class web_display: public platf::display
{
public: 
  web_display(const int width, const int height, const structs::string& title, const structs::string& displElemId);
  ~web_display();
  void clear(const float r, const float g, const float b, const float a);
  
  virtual void begin_frame();
  virtual void end_frame();
  virtual void init();
  virtual void update();

  virtual void setCursorPos(const int x, const int y);

  //fullscreen
  virtual bool isFullscreen();
  //virtual bool getFullscreenToggleable() const;
  //extract top two methods to display class
  static web_display* active_display;
  
  //WASM event handlers
  static EM_BOOL handle_fullscreen_toggle(int eventType, const void *reserved, void *userData);
  static EM_BOOL handle_resize(int eventType, const EmscriptenUiEvent *e, void *userData);
  static EM_BOOL handle_keyevent(int eventType, const EmscriptenKeyboardEvent* keyEvent, void* userData);

  virtual void toggleFullscreen(const bool setfullscreen);

  virtual math::vec2 getMousePos(bool norm= true);

  static int keyCodeToInputKey_impl(int code);
  //static int joyCodeToInputButton(int code);

  virtual int keyCodeToInputKey(int keyCode);
  virtual int inputKeyToKeyCode(int inputKey);

  //void handle_joystick(/*const SDL_Event* e*/);
  void handle_canvas();
  void on_canvas_resize();

  protected:
    structs::string m_displayElementId;
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE m_context;
//private:
  
};

#endif
