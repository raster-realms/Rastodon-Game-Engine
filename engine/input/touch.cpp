#include "./touch.h"

namespace input {

  touch::finger touch::fingers[touch::TOUCH_MAX]= {};
  bool touch::screen= false;

  static touch::finger* finger_of(int id)
  {
    for(int i=0; i< touch::TOUCH_MAX; i++){
      touch::finger& f= touch::fingers[i];
      if(f.down && !f.lifted && f.id == id) return &f;
    }
    return NULL;
  }

  void touch::press(int id, int x, int y)
  {
    finger* f= finger_of(id);
    for(int i=0; i< TOUCH_MAX && f == NULL; i++){
      if(!fingers[i].down) f= &fingers[i];
    }
    if(f == NULL) return;
    f->down= true;
    f->fresh= true;
    f->lifted= false;
    f->id= id;
    f->x= x;
    f->y= y;
  }

  void touch::move(int id, int x, int y)
  {
    finger* f= finger_of(id);
    if(f == NULL) return;
    f->x= x;
    f->y= y;
  }

  void touch::lift(int id)
  {
    finger* f= finger_of(id);
    if(f == NULL) return;
    if(f->fresh) f->lifted= true;
    else f->down= false;
  }

  void touch::lift_all()
  {
    for(int i=0; i< TOUCH_MAX; i++) fingers[i]= finger();
  }

  void touch::next_frame()
  {
    for(int i=0; i< TOUCH_MAX; i++){
      finger& f= fingers[i];
      if(f.fresh) f.fresh= false;
      else if(f.lifted) f= finger();
    }
  }

}
