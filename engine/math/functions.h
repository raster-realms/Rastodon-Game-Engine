#ifndef ENGINE_MATH_FUNCTIONS_H_
#define ENGINE_MATH_FUNCTIONS_H_

#include "../dll.h"
#include "./constants.h"

#include <utility>

// A check of the debug builds: says what failed and where, and goes on.
#ifdef ENV_MODE_DEBUG
#define MATH_ASSERT(expr)                                                      \
  ((expr) ? (void)0                                                            \
          : ::math::assert_failed(__FILE__, __LINE__, __FUNCTION__, #expr))
#else
#define MATH_ASSERT(expr) ((void)0)
#endif

namespace math {

void
assert_failed(const char* file, int line, const char* function, const char* expr);

// absolute value
inline int
abs(const int n)
{
  int const mask = n >> (sizeof(int) * cBYTE_SIZE - 1);
  return ((n ^ mask) - mask);
}
inline float
fabs(const float x)
{
  return (x < 0) ? -x : x;
}
inline float
fabsf(const float x)
{
  return fabs(x);
}

// limits functions
template<typename T>
inline bool
is_nan(const T& value)
{
  return value != value;
}
template<typename T>
inline bool
is_valid(const T& value)
{
  return !is_nan(value);
}

// universal functions
template<typename T>
inline T
fmin(const T a, const T b)
{
  return a < b ? a : b;
}
template<typename T>
inline T
fmin(const T a, const T b, const T c)
{
  return (a < b && a < c) ? a : ((b < a && b < c) ? b : c);
}

template<class T>
inline T
fmax(const T a, const T b)
{
  return a > b ? a : b;
}
template<typename T>
inline T
fmax(const T a, const T b, const T c)
{
  return (a > b && a > c) ? a : ((b > a && b > c) ? b : c);
}

template<typename T>
inline int
floor(T x)
{
  int xi = (int)x;
  return x < xi ? xi - 1 : xi;
}
template<typename T>
inline int
ceil(T x)
{
  int xi = (int)x;
  return x > xi ? xi + 1 : xi;
}

template<typename T>
inline int
round(T x)
{
  return (x >= 0.0f) ? floor(x + 0.5f) : ceil(x - 0.5f);
}

template<class T>
inline T
clamp(const T x, const T a, const T b)
{
  return x < a ? a : (x > b ? b : x);
}
template<class T>
inline T
sign(const T x)
{
  return x > 0 ? 1 : (x < 0 ? -1 : 0);
}

// (the standard one: another of the same name would clash with it for our types)
using std::swap;

// rands
extern ENGINE_DATA int vRSEED;
void
rand_seed(const int seed);
int
rand();
float
randf();

// fast sin/cos/tan functions
extern ENGINE_DATA float* cos_look;
extern ENGINE_DATA float* sin_look;
extern ENGINE_DATA float* arcsin_look;
extern ENGINE_DATA float* tan_look;

void
build_angle_tables();

inline float
fast_angle(const float theta, float* table)
{
  float theta_deg = cRAD2DEG * theta;
  int theta_int = math::floor(theta_deg);
  float theta_frac = theta_deg - theta_int;
  theta_int %= 360;
  if (theta_int < 0)
    theta_int += 360;
  // interpolate value from table
  return theta_frac * table[theta_int + 1] +
         (1.0f - theta_frac) * table[theta_int];
}

inline float
fast_sin(const float theta)
{
  return fast_angle(theta, sin_look);
}
inline float
fast_arcsin(const float sininp)
{
  // (the table is for 0..1, the other half is its mirror)
  const float sign_ = sininp < 0.0f ? -1.0f : 1.0f;
  const float seek_ = fmin(sign_ * sininp, 1.0f) * 1000.0f;
  const int seek_int = fmin((int)seek_, 999);
  const float _frac = seek_ - seek_int;
  return sign_ *
         (_frac * arcsin_look[seek_int + 1] + (1.0f - _frac) * arcsin_look[seek_int]);
}
inline float
fast_arccos(const float cosinp)
{
  return cPIo2 - fast_arcsin(cosinp);
}
inline float
fast_cos(const float theta)
{
  return fast_angle(theta, cos_look);
}
inline float
fast_tan(const float theta)
{
  return fast_angle(theta, tan_look);
}
inline void
fast_sincos(const float theta, float* sin, float* cos)
{
  *sin = fast_sin(theta);
  *cos = fast_cos(theta);
}

inline float
atan(float z)
{
  const float n1 = 0.97239411f;
  const float n2 = -0.19194795f;
  return (n1 + n2 * z * z) * z;
}

inline float
atan2(float y, float x)
{
  if (x != 0.0f) {
    if (math::fabs(x) > math::fabs(y)) {
      const float z = y / x;
      if (x > 0.0) {
        return atan(z);
      } // atan2(y,x) = atan(y/x) if x > 0
      else if (y >= 0.0) {
        return atan(z) + cPI;
      } // atan2(y,x) = atan(y/x) + PI if x < 0, y >= 0
      else {
        return atan(z) - cPI;
      }    // atan2(y,x) = atan(y/x) - PI if x < 0, y < 0
    } else // use property atan(y/x) = PI/2 - atan(x/y) if |y/x| > 1.
    {
      const float z = x / y;
      if (y > 0.0) {
        return -atan(z) + cPI / 2.0f;
      } // atan2(y,x) = PI/2 - atan(x/y) if |y/x| > 1, y > 0
      else {
        return -atan(z) - cPI / 2.0f;
      } // atan2(y,x) = -PI/2 - atan(x/y) if |y/x| > 1, y < 0
    }
  } else {
    if (y > 0.0f) {
      return cPI / 2.0f;
    } // x = 0, y > 0
    else if (y < 0.0f) {
      return -cPI / 2.0f;
    } // x = 0, y < 0
  }
  return 0.0f; // x,y = 0. Could return NaN instead.
}

} // namespace math

#define USE_MATH_H_IMPL
#ifdef USE_MATH_H_IMPL

#include <utility>
#include <math.h>

namespace math {

inline float
powf(float base, float exp)
{
  return ::powf(base, exp);
}

inline float
sqrtf(const float x)
{
  return ::sqrtf(x);
}

} // namespace math

#else

namespace math {

// TODO: or integrate https://git.musl-libc.org/cgit/musl/tree/src/math/pow.c as
// implementation

inline float
powf(float base, float exp)
{
  return 0.0;
}

// Newton-Raphson sqrtf

inline float
sqrtf(const float x)
{
  float guess = 1;
  int k = 0;
  while (k < 10 && fabs(guess * guess - x) >= cEPS_SQRT) {
    guess = ((x / guess) + guess) / 2;
    k++;
  }

  return guess;
}

} // namespace math

#endif

#undef USE_MATH_H_IMPL

#endif
