#include "./displayhndl.h"
#include "./display.h"

#include "../macros.h"

namespace platf {

  display_hndl::display_hndl(platf::display* displ):
    display(NULL)
  { set_display(displ); }
  display_hndl::~display_hndl() { unset_display(); }

  void display_hndl::on_window_resize(const int winWidth, const int winHeight){}

  void display_hndl::set_display(platf::display* displ)
  {
    unset_display();
    display= displ;
    if(display != NULL){
      if(display->__receivers.find(this) == display->__receivers.end()){
        display->__receivers.push_back(this);
      }
    }
  }
  void display_hndl::unset_display()
  {
    if(display == NULL) return;
    display->__receivers.remove(
      display->__receivers.find(this)
    );
  }

}