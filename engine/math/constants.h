#ifndef ENGINE_MATH_CONSTANTS_H_
#define ENGINE_MATH_CONSTANTS_H_

// float stuff
#define cINF ((float)0x7F800000)
#define cNINF ((float)0xFF800000)
#define cQNAN ((float)0x7FC00000)

#define cFLOAT_LARGEST (3.402823466e+38F)
#define cFLOAT_SMALLEST (1.175494351e-38F)

#define cPI 3.14159265358979323846f
#define cPI2 (cPI * 2.0f)
#define cPIo2 (cPI / 2.0f)
#define cPIo4 (cPI / 4.0f)
#define cPIinv ((float)0.318309886f)

// defines for small numbers
#define cEPS_E4 (float)(1E-9)
#define cEPS_E5 (float)(1E-8)
#define cEPS_SQRT (float)(1E-6)

// degrees conversion
#define cDEG2RAD (cPI / 180.0f)
#define cRAD2DEG (180.0f / cPI)

// random gen constants
#define cRAND_A 1103515245
#define cRAND_C 12345
#define cRAND_MAX_BITS 31
#define cRAND_MAX (1 << cRAND_MAX_BITS) - 1

// add parametric constants

// special matrices, vectors and quaternions
#define cGLOBAL_VEC_SIDE ::math::vec3(1.0f, 0.0f, 0.0f)
#define cGLOBAL_VEC_FORWARD ::math::vec3(0.0f, 1.0f, 0.0f)
#define cGLOBAL_VEC_UP ::math::vec3(0.0f, 0.0f, 1.0f)

#define cVEC_ZERO ::math::vec3(0.0f, 0.0f, 0.0f)
#define cVEC_ONE ::math::vec3(1.0f, 1.0f, 1.0f)

#define cVEC4_ZERO ::math::vec4(0.0f, 0.0f, 0.0f, 0.0f)

#define cZERO_QUAT ::math::quat()

// #define cMAT_ZERO math::mat4(0.0f)

// colors

#define cCOLOR_BLACK ::math::vec4(0.0f, 0.0f, 0.0f, 1.0f)
#define cCOLOR_WHITE ::math::vec4(1.0f, 1.0f, 1.0f, 1.0f)
#define cCOLOR_RED ::math::vec4(1.0f, 0.0f, 0.0f, 1.0f)
#define cCOLOR_GREEN ::math::vec4(0.0f, 1.0f, 0.0f, 1.0f)
#define cCOLOR_BLUE ::math::vec4(0.0f, 0.0f, 1.0f, 1.0f)

// misc
#define cBYTE_SIZE 8

#endif
