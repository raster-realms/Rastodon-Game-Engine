#include "./display.h"
#include "../input.h"

namespace platf
{

  display::display(const uint32 width, const uint32 height, const structs::string& title):
      m_width(width)
    , m_height(height)
    , m_title(title)
  {
    //init keyboard
    input::keyboard::fill_keystrmap();
    input::keyboard::clear_pressed_map();

    //init mouse
    input::mouse::init_mouse();

    //init joysticks
    input::joystick::init_joysticks();
  }
  display::~display(){}

  void display::run(bool (*frame)())
  {
    while (frame()) {
    }
  }

}
