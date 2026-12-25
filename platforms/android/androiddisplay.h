#ifndef RASTODON_ANDROIDDISPLAY_H_
#define RASTODON_ANDROIDDISPLAY_H_

#include <engine/platf.h>

#include <EGL/egl.h>

struct android_app;

// the phone's screen: an EGL surface on the activity's window, with touch,
// gamepads and keys
class android_display : public platf::display
{
public:
  android_display(const int width, const int height, const structs::string& title);
  ~android_display();

  void clear(const float r, const float g, const float b, const float a);
  virtual void begin_frame();
  virtual void end_frame();
  virtual void init();
  virtual void update();
  virtual void setCursorPos(const int x, const int y);
  virtual bool isFullscreen();
  virtual void toggleFullscreen(const bool setfullscreen);
  virtual math::vec2 getMousePos(bool norm = true);
  virtual int keyCodeToInputKey(int keyCode);
  virtual int inputKeyToKeyCode(int inputKey);

  // the activity's messages (android_app's callbacks)
  static void on_command(android_app* app, int command);

  static android_display* active_display;

private:
  void open_surface();
  void close_surface();
  // all that waits; until the game is on the screen again if it is not
  void hear_system();

  EGLDisplay m_egl;
  EGLConfig m_config;
  EGLContext m_context;
  EGLSurface m_surface;
};

#endif
