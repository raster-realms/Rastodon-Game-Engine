#include "./sdldisplay.h"

#include <engine/input.h>

int sdl_display::inputKeyToKeyCode(int code)
{
  switch (code)
  {
    //function
    case input::keyboard::KEY_F1: return SDL_SCANCODE_F1;
    case input::keyboard::KEY_F2: return SDL_SCANCODE_F2;
    case input::keyboard::KEY_F3: return SDL_SCANCODE_F3;
    case input::keyboard::KEY_F4: return SDL_SCANCODE_F4;
    case input::keyboard::KEY_F5: return SDL_SCANCODE_F5;
    case input::keyboard::KEY_F6: return SDL_SCANCODE_F6; 
    case input::keyboard::KEY_F7: return SDL_SCANCODE_F7;
    case input::keyboard::KEY_F8: return SDL_SCANCODE_F8; 
    case input::keyboard::KEY_F9: return SDL_SCANCODE_F9;
    
    //special
    case input::keyboard::KEY_LEFT: SDL_SCANCODE_LEFT;
    case input::keyboard::KEY_RIGHT: SDL_SCANCODE_RIGHT;
    case input::keyboard::KEY_UP: SDL_SCANCODE_UP;
    case input::keyboard::KEY_DOWN: SDL_SCANCODE_DOWN;
    
    case input::keyboard::KEY_SPACE: return SDL_SCANCODE_SPACE;

    case input::keyboard::KEY_ENTER: return SDL_SCANCODE_RETURN;

    case input::keyboard::KEY_TAB: return SDL_SCANCODE_TAB;
    /*case SDL_SCANCODE_AC_HOME:*/
    case input::keyboard::KEY_ESCAPE: return SDL_SCANCODE_ESCAPE;
    case input::keyboard::KEY_DELETE: return SDL_SCANCODE_DELETE;
    /*
    case SDL_SCANCODE_LSHIFT:
    case SDL_SCANCODE_RSHIFT: return input::keyboard::KEY_SHIFT;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL: return input::keyboard::KEY_CTRL;
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT: return input::keyboard::KEY_ALT;
    */
    //symbolic
    case input::keyboard::KEY_0: return SDL_SCANCODE_0;
    case input::keyboard::KEY_1: return SDL_SCANCODE_1;
    case input::keyboard::KEY_2: return SDL_SCANCODE_2;
    case input::keyboard::KEY_3: return SDL_SCANCODE_3;
    case input::keyboard::KEY_4: return SDL_SCANCODE_4;
    case input::keyboard::KEY_5: return SDL_SCANCODE_5;
    case input::keyboard::KEY_6: return SDL_SCANCODE_6;
    case input::keyboard::KEY_7: return SDL_SCANCODE_7;
    case input::keyboard::KEY_8: return SDL_SCANCODE_8;
    case input::keyboard::KEY_9: return SDL_SCANCODE_9;

    case input::keyboard::KEY_KP_0: return SDL_SCANCODE_KP_0;
    case input::keyboard::KEY_KP_1: return SDL_SCANCODE_KP_1;
    case input::keyboard::KEY_KP_2: return SDL_SCANCODE_KP_2;
    case input::keyboard::KEY_KP_3: return SDL_SCANCODE_KP_3;
    case input::keyboard::KEY_KP_4: return SDL_SCANCODE_KP_4;
    case input::keyboard::KEY_KP_5: return SDL_SCANCODE_KP_5;
    case input::keyboard::KEY_KP_6: return SDL_SCANCODE_KP_6;
    case input::keyboard::KEY_KP_7: return SDL_SCANCODE_KP_7;
    case input::keyboard::KEY_KP_8: return SDL_SCANCODE_KP_8;
    case input::keyboard::KEY_KP_9: return SDL_SCANCODE_KP_9;

    case input::keyboard::KEY_A: return SDL_SCANCODE_A;
    case input::keyboard::KEY_B: return SDL_SCANCODE_B;

    case input::keyboard::KEY_C: return SDL_SCANCODE_C;
    case input::keyboard::KEY_D: return SDL_SCANCODE_D;
    case input::keyboard::KEY_E: return SDL_SCANCODE_E;
    case input::keyboard::KEY_F: return SDL_SCANCODE_F;
    case input::keyboard::KEY_G: return SDL_SCANCODE_G;
    case input::keyboard::KEY_H: return SDL_SCANCODE_H;
    case input::keyboard::KEY_I: return SDL_SCANCODE_I;
    case input::keyboard::KEY_J: return SDL_SCANCODE_J;
    case input::keyboard::KEY_K: return SDL_SCANCODE_K;
    case input::keyboard::KEY_L: return SDL_SCANCODE_L;
    case input::keyboard::KEY_M: return SDL_SCANCODE_M;
    case input::keyboard::KEY_N: return SDL_SCANCODE_N;
    case input::keyboard::KEY_O: return SDL_SCANCODE_O;
    case input::keyboard::KEY_P: return SDL_SCANCODE_P;
    case input::keyboard::KEY_Q: return SDL_SCANCODE_Q;
    case input::keyboard::KEY_R: return SDL_SCANCODE_R;
    case input::keyboard::KEY_S: return SDL_SCANCODE_S;
    case input::keyboard::KEY_T: return SDL_SCANCODE_T;
    case input::keyboard::KEY_U: return SDL_SCANCODE_U;
    case input::keyboard::KEY_V: return SDL_SCANCODE_V;
    case input::keyboard::KEY_W: return SDL_SCANCODE_W;

    case input::keyboard::KEY_X: return SDL_SCANCODE_X;
    case input::keyboard::KEY_Y: return SDL_SCANCODE_Y;
    case input::keyboard::KEY_Z: return SDL_SCANCODE_Z;
  }
  return SDL_SCANCODE_UNKNOWN;
}

int sdl_display::keyCodeToInputKey(int code) 
{
  switch (code)
  {
    //function
    case SDL_SCANCODE_F1: return input::keyboard::KEY_F1;
    case SDL_SCANCODE_F2: return input::keyboard::KEY_F2;
    case SDL_SCANCODE_F3: return input::keyboard::KEY_F3;
    case SDL_SCANCODE_F4: return input::keyboard::KEY_F4;
    case SDL_SCANCODE_F5: return input::keyboard::KEY_F5;
    case SDL_SCANCODE_F6: return input::keyboard::KEY_F6;
    case SDL_SCANCODE_F7: return input::keyboard::KEY_F7;
    case SDL_SCANCODE_F8: return input::keyboard::KEY_F8;
    case SDL_SCANCODE_F9: return input::keyboard::KEY_F9;

    //special
    case SDL_SCANCODE_LEFT: return input::keyboard::KEY_LEFT;
    case SDL_SCANCODE_RIGHT: return input::keyboard::KEY_RIGHT;
    case SDL_SCANCODE_UP: return input::keyboard::KEY_UP;
    case SDL_SCANCODE_DOWN: return input::keyboard::KEY_DOWN;

    case SDL_SCANCODE_SPACE: return input::keyboard::KEY_SPACE;
    case SDL_SCANCODE_RETURN: return input::keyboard::KEY_ENTER;

    case SDL_SCANCODE_TAB: return input::keyboard::KEY_TAB;
    case SDL_SCANCODE_AC_HOME:

    case SDL_SCANCODE_ESCAPE: return input::keyboard::KEY_ESCAPE;
    case SDL_SCANCODE_DELETE: return input::keyboard::KEY_DELETE;
    case SDL_SCANCODE_BACKSPACE: return input::keyboard::KEY_DELETE; // (erases, as Delete)

    case SDL_SCANCODE_LSHIFT:
    case SDL_SCANCODE_RSHIFT: return input::keyboard::KEY_SHIFT;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL: return input::keyboard::KEY_CTRL;
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT: return input::keyboard::KEY_ALT;

    //symbolic
    case SDL_SCANCODE_0: return input::keyboard::KEY_0;
    case SDL_SCANCODE_1: return input::keyboard::KEY_1;
    case SDL_SCANCODE_2: return input::keyboard::KEY_2;
    case SDL_SCANCODE_3: return input::keyboard::KEY_3;
    case SDL_SCANCODE_4: return input::keyboard::KEY_4;
    case SDL_SCANCODE_5: return input::keyboard::KEY_5;
    case SDL_SCANCODE_6: return input::keyboard::KEY_6;
    case SDL_SCANCODE_7: return input::keyboard::KEY_7;
    case SDL_SCANCODE_8: return input::keyboard::KEY_8;
    case SDL_SCANCODE_9: return input::keyboard::KEY_9;
    case SDL_SCANCODE_KP_0: return input::keyboard::KEY_KP_0;
    case SDL_SCANCODE_KP_1: return input::keyboard::KEY_KP_1;
    case SDL_SCANCODE_KP_2: return input::keyboard::KEY_KP_2;
    case SDL_SCANCODE_KP_3: return input::keyboard::KEY_KP_3;
    case SDL_SCANCODE_KP_4: return input::keyboard::KEY_KP_4;
    case SDL_SCANCODE_KP_5: return input::keyboard::KEY_KP_5;
    case SDL_SCANCODE_KP_6: return input::keyboard::KEY_KP_6;
    case SDL_SCANCODE_KP_7: return input::keyboard::KEY_KP_7;
    case SDL_SCANCODE_KP_8: return input::keyboard::KEY_KP_8;
    case SDL_SCANCODE_KP_9: return input::keyboard::KEY_KP_9;
    case SDL_SCANCODE_A: return input::keyboard::KEY_A;
    case SDL_SCANCODE_B: return input::keyboard::KEY_B;
    case SDL_SCANCODE_C: return input::keyboard::KEY_C;
    case SDL_SCANCODE_D: return input::keyboard::KEY_D;
    case SDL_SCANCODE_E: return input::keyboard::KEY_E;
    case SDL_SCANCODE_F: return input::keyboard::KEY_F;
    case SDL_SCANCODE_G: return input::keyboard::KEY_G;
    case SDL_SCANCODE_H: return input::keyboard::KEY_H;
    case SDL_SCANCODE_I: return input::keyboard::KEY_I;
    case SDL_SCANCODE_J: return input::keyboard::KEY_J;
    case SDL_SCANCODE_K: return input::keyboard::KEY_K;
    case SDL_SCANCODE_L: return input::keyboard::KEY_L;
    case SDL_SCANCODE_M: return input::keyboard::KEY_M;
    case SDL_SCANCODE_N: return input::keyboard::KEY_N;
    case SDL_SCANCODE_O: return input::keyboard::KEY_O;
    case SDL_SCANCODE_P: return input::keyboard::KEY_P;
    case SDL_SCANCODE_Q: return input::keyboard::KEY_Q;
    case SDL_SCANCODE_R: return input::keyboard::KEY_R;
    case SDL_SCANCODE_S: return input::keyboard::KEY_S;
    case SDL_SCANCODE_T: return input::keyboard::KEY_T;
    case SDL_SCANCODE_U: return input::keyboard::KEY_U;
    case SDL_SCANCODE_V: return input::keyboard::KEY_V;
    case SDL_SCANCODE_W: return input::keyboard::KEY_W;
    case SDL_SCANCODE_X: return input::keyboard::KEY_X;
    case SDL_SCANCODE_Y: return input::keyboard::KEY_Y;
    case SDL_SCANCODE_Z: return input::keyboard::KEY_Z;
  }
  return input::keyboard::KEY_NONE;
}

int sdl_display::joyCodeToInputButton(int code)
{
  switch (code)
  {
    case SDL_CONTROLLER_BUTTON_A: return input::joystick::BUTTON_A;
    case SDL_CONTROLLER_BUTTON_B: return input::joystick::BUTTON_B;
    case SDL_CONTROLLER_BUTTON_X: return input::joystick::BUTTON_X;
    case SDL_CONTROLLER_BUTTON_Y: return input::joystick::BUTTON_Y;
    case SDL_CONTROLLER_BUTTON_BACK: return input::joystick::BUTTON_BACK;
    case SDL_CONTROLLER_BUTTON_GUIDE: return input::joystick::BUTTON_GUIDE;
    case SDL_CONTROLLER_BUTTON_START: return input::joystick::BUTTON_START;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return input::joystick::BUTTON_LEFT_SHOULDER;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return input::joystick::BUTTON_RIGHT_SHOULDER;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return input::joystick::BUTTON_DPAD_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return input::joystick::BUTTON_DPAD_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return input::joystick::BUTTON_DPAD_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return input::joystick::BUTTON_DPAD_RIGHT;
    case SDL_CONTROLLER_BUTTON_MAX: return input::joystick::BUTTON_MAX;
  }
  return input::joystick::BUTTON_NONE;
}