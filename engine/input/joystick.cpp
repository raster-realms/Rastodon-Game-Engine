#include "../platf.h"
#include "./joystick.h"

#include "./enums.h"

namespace input {


  bool joystick::button_pressed[joystick::BUTTON_SIZE]= {};
  int joystick::axis_dir[joystick::dir_axis::AXIS_SIZE]= {};

  joystick::pad_state joystick::pads[joystick::PAD_MAX]= {};
  bool (*joystick::rumble)(int pad, float low, float high, int ms)= NULL;

  structs::list<input_hndl*> joystick::__receivers= structs::list<input_hndl*>();


  void joystick::init_joysticks()
  {
    for(uint32 bi=0; bi< joystick::BUTTON_SIZE; bi++) { button_pressed[bi]= button_state::RELEASED; }
    axis_dir[dir_axis::AXIS_H] =0;
    axis_dir[dir_axis::AXIS_V] =0;
  }

  void joystick::trigger(const int dir, const joystick::dir_axis axis)
  {
    axis_dir[axis]= dir;
    for(int hi=0; hi< __receivers.size(); hi++) __receivers[hi]->handle_joystickDirEvent(dir, axis);
  }

  void joystick::trigger(joystick::button_code code, input::button_state state)
  {
    input::joystick::button_pressed[code]= state;
    for(int hi=0; hi< __receivers.size(); hi++) __receivers[hi]->handle_joystickButtonEvent(code, state);
  }

}