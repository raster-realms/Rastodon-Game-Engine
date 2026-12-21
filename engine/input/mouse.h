#ifndef ENGINE_INPUT_MOUSE_H_
#define ENGINE_INPUT_MOUSE_H_

#include "../dll.h"
#include "../platf.h"
#include "./enums.h"
#include "./inputhndl.h"

namespace input{
  
  class mouse
  {
  public:
    enum button_code {
      BUTTON_LEFT =0,
      BUTTON_MIDDLE =1,
      BUTTON_RIGHT =2,
      BUTTON_SIZE =3,
    };

    static void init_mouse();
    //mouse();

    //static mouse* instance();

    //data lookup
    static ENGINE_DATA int mx, my;
    static ENGINE_DATA bool button_pressed[mouse::BUTTON_SIZE];
    static ENGINE_DATA int wheel_x, wheel_y;

    static ENGINE_DATA structs::list<input_hndl*> __receivers;

    static void triggerwheel(const int dirx, const int diry);
    //static void triggermotion(const int x, const int y, const int width, const int height);
    static void triggerbutton(button_code code, input::button_state state);

  //protected:
    //static mouse* m_instance;
  };
}

#endif