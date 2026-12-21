#include "../platf.h"
#include "./mouse.h"

#include "./enums.h"

namespace input {

  structs::list<input_hndl*> mouse::__receivers= structs::list<input_hndl*>();

  bool mouse::button_pressed[mouse::BUTTON_SIZE]= {};

  int mouse::mx =0;
  int mouse::my =0;
  int mouse::wheel_x =0;
  int mouse::wheel_y =0;

  void mouse::init_mouse()
  {
    button_pressed[mouse::BUTTON_LEFT]= button_state::RELEASED;
    button_pressed[mouse::BUTTON_MIDDLE]= button_state::RELEASED;
    button_pressed[mouse::BUTTON_RIGHT]= button_state::RELEASED;
  }

  void mouse::triggerwheel(const int dirx, const int diry)
  {
    wheel_x= dirx;
    wheel_y= diry;
    for(int hi=0; hi< __receivers.size(); hi++) 
      __receivers[hi]->handle_mouseWheelEvent(dirx, diry);
  }

  /*void mouse::triggermotion(const int x, const int y, const int width, const int height)
  {
    mx= x;
    my= y;
    for(int hi=0; hi< __receivers.size(); hi++)
      __receivers[hi]->handle_mouseMoveEvent(input::mouse_move_event_args(x, y, width, height));
  }*/

  void mouse::triggerbutton(button_code code, button_state state)
  {
    button_pressed[code]= state;
    for(int hi=0; hi< __receivers.size(); hi++) 
      __receivers[hi]->handle_mouseButtonEvent(code, state);
  }

}