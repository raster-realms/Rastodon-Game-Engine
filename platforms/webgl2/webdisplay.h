#ifndef GAME_WEBDISPLAY_H_
#define GAME_WEBDISPLAY_H_

#include <engine/platf.h>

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
  // the browser asks for each frame: nothing after this call runs, and what the
  // game has on its stack stays
  virtual void run(bool (*frame)());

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
  static EM_BOOL handle_mouse(int eventType, const EmscriptenMouseEvent* e, void* userData);
  static EM_BOOL handle_wheel(int eventType, const EmscriptenWheelEvent* e, void* userData);
  static EM_BOOL handle_touch(int eventType, const EmscriptenTouchEvent* e, void* userData);
  static EM_BOOL handle_blur(int eventType, const EmscriptenFocusEvent* e, void* userData);

  virtual void toggleFullscreen(const bool setfullscreen);

  virtual math::vec2 getMousePos(bool norm= true);

  static int keyCodeToInputKey_impl(int code);
  //static int joyCodeToInputButton(int code);

  virtual int keyCodeToInputKey(int keyCode);
  virtual int inputKeyToKeyCode(int inputKey);

  // where every axis and button of the pads is now
  void read_pads();
  void handle_canvas();
  void on_canvas_resize();

  protected:
    structs::string m_displayElementId;
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE m_context;
//private:
  
};

#endif
