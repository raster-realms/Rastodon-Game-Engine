#ifndef ENGINE_INPUT_JOYSTICK_H_
#define ENGINE_INPUT_JOYSTICK_H_

#include "../dll.h"
#include "../platf.h"
#include "./enums.h"
#include "./inputhndl.h"

namespace input {
  
  class joystick
  {
  public:
    enum button_code{
      BUTTON_NONE =0,
      BUTTON_A =1,
      BUTTON_B =2,
      BUTTON_X =3,
      BUTTON_Y =4,
      BUTTON_START =5,
      BUTTON_BACK =6,
      BUTTON_GUIDE =7,
      BUTTON_MAX =8,
      BUTTON_LEFT_SHOULDER =9,
      BUTTON_RIGHT_SHOULDER =10,
      BUTTON_DPAD_UP =11,
      BUTTON_DPAD_DOWN =12,
      BUTTON_DPAD_LEFT =13,
      BUTTON_DPAD_RIGHT =14,
      BUTTON_SIZE =15
    };

    enum dir_axis{
      AXIS_H,
      AXIS_V,
      AXIS_SIZE
    };

    // what is plugged in, each in a place it keeps until it is pulled out. A
    // pad SDL knows has its axes and buttons in SDL's own order (standard: sticks
    // left x, y, right x, y -1..1, triggers left, right 0..1); a wheel or a stick
    // has them as it numbers them, its hats after the buttons: four each, up,
    // right, down, left
    static const int PAD_MAX =4;
    static const int PAD_AXES =12;
    static const int PAD_BUTTONS =64;
    struct pad_state{
      bool connected;
      bool standard;
      char name[64];
      char id[40]; // the kind of device, the same each time it is plugged in
      int axes;
      int buttons;
      float axis[PAD_AXES];
      bool axis_known[PAD_AXES]; // told its place yet (a pedal at rest may be at either end)
      bool button[PAD_BUTTONS];
    };
    static ENGINE_DATA pad_state pads[PAD_MAX];
    // shakes a pad, low and high 0..1, for ms: set by the display (NULL: it can't)
    static ENGINE_DATA bool (*rumble)(int pad, float low, float high, int ms);

    static void init_joysticks();

    //data lookup
    static ENGINE_DATA bool button_pressed[joystick::BUTTON_SIZE];
    static ENGINE_DATA int axis_dir[dir_axis::AXIS_SIZE];

    static ENGINE_DATA structs::list<input_hndl*> __receivers;
    static void trigger(const int dir, const dir_axis axis);
    static void trigger(button_code code, input::button_state state);
  //protected:
    //static joystick* m_instance;
    
  };

}
#endif