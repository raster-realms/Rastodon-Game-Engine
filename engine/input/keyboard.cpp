#include "../platf.h"
#include "./keyboard.h"

#include "./enums.h"

namespace input{

  const uint32 keyboard::MODKEY_CTRL = (keyboard::MODKEY_LCTRL | keyboard::MODKEY_RCTRL);
  const uint32 keyboard::MODKEY_SHIFT = (keyboard::MODKEY_LSHIFT | keyboard::MODKEY_RSHIFT);
  const uint32 keyboard::MODKEY_ALT = (keyboard::MODKEY_LALT | keyboard::MODKEY_RALT);
  const uint32 keyboard::MODKEY_META = (keyboard::MODKEY_LMETA | keyboard::MODKEY_RMETA);

  structs::string keyboard::keycode_str[KEY_SIZE]= {};
  bool keyboard::key_pressed[KEY_SIZE]= {};
  keyboard::mod_keys keyboard::modstate= MODKEY_NONE;

  structs::list<input_hndl*> keyboard::__receivers= structs::list<input_hndl*>();

  void keyboard::clear_pressed_map()
  { 
    for(int ki=0; ki< KEY_SIZE; ki++) key_pressed[ki]= button_state::RELEASED;
  }

  void keyboard::trigger(key_code code, button_state state, keyboard::mod_keys mods)
  {
    ASSERT(code < KEY_SIZE);
    key_pressed[code]= (state == button_state::PRESSED);
    modstate= mods;
    for(int hi=0; hi< __receivers.size(); hi++)
    {
      __receivers[hi]->handle_keyevent(input::key_event_args(code, state, modstate));
    }
  }

  //keycode strings  
  void keyboard::fill_keystrmap()
  {
    //keycode_str[256]= {};
    keycode_str[keyboard::KEY_NONE]= "None";

    //special
    keycode_str[keyboard::KEY_UP]= "Up";
    keycode_str[keyboard::KEY_DOWN]= "Down";
    keycode_str[keyboard::KEY_LEFT]= "Left";
    keycode_str[keyboard::KEY_RIGHT]= "Right";

    keycode_str[keyboard::KEY_ENTER]= "Enter";
    keycode_str[keyboard::KEY_SPACE]= "Space";

    keycode_str[keyboard::KEY_SHIFT]= "Shift";
    keycode_str[keyboard::KEY_CTRL]= "Ctrl";
    keycode_str[keyboard::KEY_ALT]= "Alt";
    keycode_str[keyboard::KEY_TAB]= "Tab";
    
    keycode_str[keyboard::KEY_ESCAPE]= "Escape";
    keycode_str[keyboard::KEY_DELETE]= "Delete";

    //symbolic
    keycode_str[keyboard::KEY_0]= "0";
    keycode_str[keyboard::KEY_1]= "1";
    keycode_str[keyboard::KEY_2]= "2";
    keycode_str[keyboard::KEY_3]= "3";
    keycode_str[keyboard::KEY_4]= "4";
    keycode_str[keyboard::KEY_5]= "5";
    keycode_str[keyboard::KEY_6]= "6";
    keycode_str[keyboard::KEY_7]= "7";
    keycode_str[keyboard::KEY_8]= "8";
    keycode_str[keyboard::KEY_9]= "9";
    keycode_str[keyboard::KEY_KP_0]= "KP0";
    keycode_str[keyboard::KEY_KP_1]= "KP1";
    keycode_str[keyboard::KEY_KP_2]= "KP2";
    keycode_str[keyboard::KEY_KP_3]= "KP3";
    keycode_str[keyboard::KEY_KP_4]= "KP4";
    keycode_str[keyboard::KEY_KP_5]= "KP5";
    keycode_str[keyboard::KEY_KP_6]= "KP6";
    keycode_str[keyboard::KEY_KP_7]= "KP7";
    keycode_str[keyboard::KEY_KP_8]= "KP8";
    keycode_str[keyboard::KEY_KP_9]= "KP9";
    keycode_str[keyboard::KEY_A]= "A";
    keycode_str[keyboard::KEY_B]= "B";
    keycode_str[keyboard::KEY_C]= "C";
    keycode_str[keyboard::KEY_D]= "D";
    keycode_str[keyboard::KEY_E]= "E";
    keycode_str[keyboard::KEY_F]= "F";
    keycode_str[keyboard::KEY_G]= "G";
    keycode_str[keyboard::KEY_H]= "H";
    keycode_str[keyboard::KEY_I]= "I";
    keycode_str[keyboard::KEY_J]= "J";
    keycode_str[keyboard::KEY_K]= "K";
    keycode_str[keyboard::KEY_L]= "L";
    keycode_str[keyboard::KEY_M]= "M";
    keycode_str[keyboard::KEY_N]= "N";
    keycode_str[keyboard::KEY_O]= "O";
    keycode_str[keyboard::KEY_P]= "P";
    keycode_str[keyboard::KEY_Q]= "Q";
    keycode_str[keyboard::KEY_R]= "R";
    keycode_str[keyboard::KEY_S]= "S";
    keycode_str[keyboard::KEY_T]= "T";
    keycode_str[keyboard::KEY_U]= "U";
    keycode_str[keyboard::KEY_V]= "V";
    keycode_str[keyboard::KEY_W]= "W";
    keycode_str[keyboard::KEY_X]= "X";
    keycode_str[keyboard::KEY_Y]= "Y";
    keycode_str[keyboard::KEY_Z]= "Z";

    //function
    keycode_str[keyboard::KEY_F1]= "F1";
    keycode_str[keyboard::KEY_F2]= "F2";
    keycode_str[keyboard::KEY_F3]= "F3";
    keycode_str[keyboard::KEY_F4]= "F4";
    keycode_str[keyboard::KEY_F5]= "F5";
    keycode_str[keyboard::KEY_F6]= "F6";
    keycode_str[keyboard::KEY_F7]= "F7";
    keycode_str[keyboard::KEY_F8]= "F8";
    keycode_str[keyboard::KEY_F9]= "F9";
  }
}