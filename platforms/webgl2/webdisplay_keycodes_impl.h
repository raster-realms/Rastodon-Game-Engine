#include "./webdisplay.h"

#include <engine/input.h>

int web_display::keyCodeToInputKey_impl(const int code)
{
  switch (code)
  {
    //function
    case 112: return input::keyboard::KEY_F1;
    case 113: return input::keyboard::KEY_F2;
    case 114: return input::keyboard::KEY_F3;
    case 115: return input::keyboard::KEY_F4;
    case 116: return input::keyboard::KEY_F5;
    case 117: return input::keyboard::KEY_F6;
    case 118: return input::keyboard::KEY_F7;
    case 119: return input::keyboard::KEY_F8;
    case 120: return input::keyboard::KEY_F9;

    //special
    case 37: return input::keyboard::KEY_LEFT;
    case 39: return input::keyboard::KEY_RIGHT;
    case 38: return input::keyboard::KEY_UP;
    case 40: return input::keyboard::KEY_DOWN;

    case 32: return input::keyboard::KEY_SPACE;
    case 13: return input::keyboard::KEY_ENTER;

    case 9: return input::keyboard::KEY_TAB;
    //case SDL_SCANCODE_AC_HOME:
    case 27: return input::keyboard::KEY_ESCAPE;
    case 46: return input::keyboard::KEY_DELETE;
    case 8: return input::keyboard::KEY_DELETE; // (erases, as Delete)

    case 16:
      return input::keyboard::KEY_SHIFT;
    case 17:
      return input::keyboard::KEY_CTRL;
    case 18:
      return input::keyboard::KEY_ALT;

    //symbolic
    case '0': return input::keyboard::KEY_0;
    case '1': return input::keyboard::KEY_1;
    case '2': return input::keyboard::KEY_2;
    case '3': return input::keyboard::KEY_3;
    case '4': return input::keyboard::KEY_4;
    case '5': return input::keyboard::KEY_5;
    case '6': return input::keyboard::KEY_6;
    case '7': return input::keyboard::KEY_7;
    case '8': return input::keyboard::KEY_8;
    case '9': return input::keyboard::KEY_9;
    case 96: return input::keyboard::KEY_KP_0;
    case 97: return input::keyboard::KEY_KP_1;
    case 98: return input::keyboard::KEY_KP_2;
    case 99: return input::keyboard::KEY_KP_3;
    case 100: return input::keyboard::KEY_KP_4;
    case 101: return input::keyboard::KEY_KP_5;
    case 102: return input::keyboard::KEY_KP_6;
    case 103: return input::keyboard::KEY_KP_7;
    case 104: return input::keyboard::KEY_KP_8;
    case 105: return input::keyboard::KEY_KP_9;
    case 'A': return input::keyboard::KEY_A;
    case 'B': return input::keyboard::KEY_B;
    case 'C': return input::keyboard::KEY_C;
    case 'D': return input::keyboard::KEY_D;
    case 'E': return input::keyboard::KEY_E;
    case 'F': return input::keyboard::KEY_F;
    case 'G': return input::keyboard::KEY_G;
    case 'H': return input::keyboard::KEY_H;
    case 'I': return input::keyboard::KEY_I;
    case 'J': return input::keyboard::KEY_J;
    case 'K': return input::keyboard::KEY_K;
    case 'L': return input::keyboard::KEY_L;
    case 'M': return input::keyboard::KEY_M;
    case 'N': return input::keyboard::KEY_N;
    case 'O': return input::keyboard::KEY_O;
    case 'P': return input::keyboard::KEY_P;
    case 'Q': return input::keyboard::KEY_Q;
    case 'R': return input::keyboard::KEY_R;
    case 'S': return input::keyboard::KEY_S;
    case 'T': return input::keyboard::KEY_T;
    case 'U': return input::keyboard::KEY_U;
    case 'V': return input::keyboard::KEY_V;
    case 'W': return input::keyboard::KEY_W;
    case 'X': return input::keyboard::KEY_X;
    case 'Y': return input::keyboard::KEY_Y;
    case 'Z': return input::keyboard::KEY_Z;
  }
  return input::keyboard::KEY_NONE;
}