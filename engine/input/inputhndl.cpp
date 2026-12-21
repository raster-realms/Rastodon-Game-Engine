#include "./inputhndl.h"

#include "./keyboard.h"
#include "./mouse.h"
#include "./joystick.h"

namespace input {

  input_hndl::input_hndl(bool regKeyb, bool regMouse, bool regJoy)
  {
    if(regKeyb){
      if(input::keyboard::__receivers.find(this) == input::keyboard::__receivers.end()){ 
        input::keyboard::__receivers.push_back(this);
      }
    }
    if(regMouse) {
      if(input::mouse::__receivers.find(this) == input::mouse::__receivers.end()){ 
        input::mouse::__receivers.push_back(this);
      }
    }
    if(regJoy){
      if(input::joystick::__receivers.find(this) == input::joystick::__receivers.end())
      input::joystick::__receivers.push_back(this);
    }
  }


  input_hndl::~input_hndl()
  {
    //unregister as keyboard handler
    input::keyboard::__receivers.remove(
      input::keyboard::__receivers.find(this)
    );
    //unregister as mouse handler
    input::mouse::__receivers.remove(
      input::mouse::__receivers.find(this)
    );
    //unregister as joystick handler
    input::joystick::__receivers.remove(
      input::joystick::__receivers.find(this)
    );
  }

  //keyboard
  void input_hndl::handle_keyevent(const key_event_args& args) {}

  //mouse
  void input_hndl::handle_mouseButtonEvent(const int code, const int buttonstate) {}
  void input_hndl::handle_mouseWheelEvent(const int dirx, const int diry) {}
  //void input_hndl::handle_mouseMoveEvent(const mouse_move_event_args& args) {}

  //joystick
  void input_hndl::handle_joystickButtonEvent(const int code, const int keystate) {}
  void input_hndl::handle_joystickDirEvent(const int dir, const int axis) {}
}