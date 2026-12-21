#ifndef ENGINE_INPUT_KEYBOARD_H_
#define ENGINE_INPUT_KEYBOARD_H_

#include "../dll.h"
#include "../platf.h"
#include "./enums.h"
#include "./inputhndl.h"

namespace input {

#define mKEY_RELEASED(args, keycode)                                           \
  (args.code == keycode && args.keystate == input::button_state::RELEASED)
#define mKEY_PRESSED(args, keycode)                                            \
  (args.code == keycode && args.keystate == input::button_state::PRESSED)

class keyboard
{
public:
  enum mod_keys
  {
    MODKEY_NONE = 0x0000,
    MODKEY_LSHIFT = 0x0001,
    MODKEY_RSHIFT = 0x0002,
    MODKEY_LCTRL = 0x0040,
    MODKEY_RCTRL = 0x0080,
    MODKEY_LALT = 0x0100,
    MODKEY_RALT = 0x0200,
    MODKEY_LMETA = 0x0400,
    MODKEY_RMETA = 0x0800,
    MODKEY_NUM = 0x1000,
    MODKEY_CAPS = 0x2000,
    MODKEY_MODE = 0x4000,
  };

  static const uint32 MODKEY_CTRL;
  static const uint32 MODKEY_SHIFT;
  static const uint32 MODKEY_ALT;
  static const uint32 MODKEY_META;

  enum key_code
  {

    KEY_NONE,

    // special
    KEY_UP,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT,

    KEY_ENTER,
    KEY_SPACE,

    KEY_SHIFT,
    KEY_CTRL,
    KEY_ALT,
    KEY_TAB,

    KEY_ESCAPE,
    KEY_DELETE,

    // symbolic
    KEY_0,
    KEY_1,
    KEY_2,
    KEY_3,
    KEY_4,
    KEY_5,
    KEY_6,
    KEY_7,
    KEY_8,
    KEY_9,

    KEY_KP_0,
    KEY_KP_1,
    KEY_KP_2,
    KEY_KP_3,
    KEY_KP_4,
    KEY_KP_5,
    KEY_KP_6,
    KEY_KP_7,
    KEY_KP_8,
    KEY_KP_9,

    KEY_A,
    KEY_B,
    KEY_C,
    KEY_D,
    KEY_E,
    KEY_F,
    KEY_G,
    KEY_H,
    KEY_I,
    KEY_J,
    KEY_K,
    KEY_L,
    KEY_M,
    KEY_N,
    KEY_O,
    KEY_P,
    KEY_Q,
    KEY_R,
    KEY_S,
    KEY_T,
    KEY_U,
    KEY_V,
    KEY_W,
    KEY_X,
    KEY_Y,
    KEY_Z,

    // function
    KEY_F1,
    KEY_F2,
    KEY_F3,
    KEY_F4,
    KEY_F5,
    KEY_F6,
    KEY_F7,
    KEY_F8,
    KEY_F9,

    KEY_SIZE
  };

  // keyboard();
  // static keyboard* instance();

  // key strings
  static void fill_keystrmap();
  static void clear_pressed_map();

  static ENGINE_DATA structs::string keycode_str[KEY_SIZE];

  // key pressed state lookup::
  static ENGINE_DATA bool key_pressed[KEY_SIZE];
  // TODO: Add key_released map.
  static ENGINE_DATA keyboard::mod_keys modstate;

  // keyboard handlers
  static ENGINE_DATA structs::list<input_hndl*> __receivers;
  static void trigger(key_code code,
                      input::button_state state,
                      keyboard::mod_keys mods);
  // protected:
  // static keyboard* m_instance;
};

}
#endif