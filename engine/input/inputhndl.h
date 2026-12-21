#ifndef ENGINE_INPUT_INPUTHNDL_H_
#define ENGINE_INPUT_INPUTHNDL_H_

#include "../ext.h"

namespace input {

  class key_event_args {
  public:
    key_event_args(const int ecode, int ekeystate, uint32 emodstate):
        code(ecode)
      , keystate(ekeystate)
      , modstate(emodstate)
    {}

    int code;
    int keystate;
    uint32 modstate;
    bool has_mod(uint32 modcode) const { return ((modstate & modcode) != 0); }
  };

  class mouse_move_event_args {
  public:
    mouse_move_event_args(const int mxa, const int mya, const int wwa, const int wha):
        mx(mxa)
      , my(mya)
      , ww(wwa)
      , wh(wha)
    {}
    int mx, my, ww, wh;
  };

  class input_hndl{
  public:

    input_hndl(bool regKeyb, bool regMouse, bool regJoy);
    virtual ~input_hndl();

    //keyboard
    virtual void handle_keyevent(const key_event_args& args);

    //mouse
    virtual void handle_mouseButtonEvent(const int code, const int buttonstate);
    virtual void handle_mouseWheelEvent(const int dirx, const int diry);
    //virtual void handle_mouseMoveEvent(const mouse_move_event_args& args);

    //joystick
    virtual void handle_joystickButtonEvent(const int code, const int keystate);
    virtual void handle_joystickDirEvent(const int dir, const int axis);
  };

}

#endif