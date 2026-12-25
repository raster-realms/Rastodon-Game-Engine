#ifndef ENGINE_INPUT_TOUCH_H_
#define ENGINE_INPUT_TOUCH_H_

#include "../dll.h"
#include "../platf.h"

namespace input {

  // The fingers on a touch screen. The display tells of them as they come; the
  // game looks at them once a frame.
  class touch
  {
  public:
    static const int TOUCH_MAX =10;
    struct finger{
      bool down;
      int x, y; // px, from the top left
      int id;     // the system's own number for it
      bool fresh; // went down since the last frame
      bool lifted;// and up again: told at the next one
    };
    // each keeps its place until it is lifted
    static ENGINE_DATA finger fingers[TOUCH_MAX];
    // the screen is worked with the fingers (a phone, a tablet)
    static ENGINE_DATA bool screen;

    static void press(int id, int x, int y);
    static void move(int id, int x, int y);
    static void lift(int id);
    static void lift_all();
    // by the display, each frame before the game looks: a finger that went down
    // and up between two frames is down for one
    static void next_frame();
  };

}
#endif
