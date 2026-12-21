#ifndef ENGINE_PLATF_DISPLAYHNDL_H_
#define ENGINE_PLATF_DISPLAYHNDL_H_

#include "../macros.h"
//#include <stdlib.h>

namespace platf {
  
  class display;

  class display_hndl
  {
  public:
    display_hndl(platf::display* displ= NULL);
    virtual ~display_hndl();

    virtual void on_window_resize(const int winWidth, const int winHeight);

    virtual void set_display(platf::display* displ);
    virtual void unset_display();
    platf::display* display;
  };

}
#endif