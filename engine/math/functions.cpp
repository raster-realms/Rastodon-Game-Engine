#include "./functions.h"
#include "../macros.h"
#include <stdlib.h>

namespace math {

void
assert_failed(const char* file, int line, const char* function, const char* expr)
{
  mLOG(platf::log_type::FATAL,
       "ASSERT:\n  %s:%d\n  %s => %s\n",
       file,
       line,
       function,
       expr);
#ifdef ENV_MODE_DEBUG
  mDEBUGBREAK();
#endif
}

// rand
int vRSEED = 123456789;
void
rand_seed(const int seed)
{
  vRSEED = seed;
}
int
rand()
{
  return vRSEED = (cRAND_A * vRSEED + cRAND_C) & cRAND_MAX;
}
float
randf()
{
  return ((float)rand() / (float)(cRAND_MAX));
}

// fast sin/cos/tan functions
float* cos_look = NULL;
float* sin_look = NULL;
float* tan_look = NULL;
float* arcsin_look = NULL;

// newton-raphson sqrtf
/*float sqrtf(const float x)
{
  return sqrtf(x);//hacked with std
  /*
  float guess = 1;
  int k= 0;
  while(k<10 && fabs(guess*guess - x) >=  cEPS_SQRT)
  {
    guess = ((x/guess) + guess) / 2;
    k++;
  }

  return guess;/
}*/

// params for order
void
build_angle_tables()
{
  // init lookup tables
  sin_look = new float[361]; // 1 extra so we can store 0-360 inclusive
  cos_look = new float[361];
  tan_look = new float[361];

  for (int i = 1; i <= 89; i++) {
    float x = cDEG2RAD * i;
    // taylor sin
    sin_look[i] =
      x - (x * x * x) / 6 + (x * x * x * x * x) / 120 -
      (x * x * x * x * x * x * x) / 5040; // + (x*x*x*x*x*x*x*x*x)/362880;
    sin_look[180 - i] = sin_look[i];
    sin_look[180 + i] = -sin_look[i];
    sin_look[360 - i] = -sin_look[i];

    // taylor cos
    cos_look[i] = 1 - (x * x) / 2 + (x * x * x * x) / 24 -
                  (x * x * x * x * x * x) / 720; // + (x*x*x*x*x*x*x)/40320;
    cos_look[180 - i] = -cos_look[i];
    cos_look[180 + i] = -cos_look[i];
    cos_look[360 - i] = cos_look[i];
  }
  sin_look[0] = sin_look[360] = sin_look[180] = cos_look[90] = cos_look[270] =
    0;
  sin_look[90] = cos_look[0] = cos_look[360] = 1;
  sin_look[270] = cos_look[180] = -1;

  for (int i = 0; i < 360; i++) {
    tan_look[i] = (cos_look[i] > cEPS_E5) ? sin_look[i] / cos_look[i] : cQNAN;
  }

  tan_look[360] = tan_look[0];

  // arc sin lookup (arc cos comes from it)
  arcsin_look = new float[1001];

  for (int i = 0; i <= 1000; i++) {
    arcsin_look[i] = ::asinf((float)i / 1000.0f);
  }
}

// pseudo-random generator
/*
  More about linear feedback shift registers:
https://en.wikipedia.org/wiki/Linear-feedback_shift_register uint16 vLFSR =
0xACE1u; uint16 bit; unsigned short prand()
{
  bit = ((vLFSR >> 0) ^ (vLFSR >> 2) ^ (vLFSR >> 3) ^ (vLFSR >> 5) ) & 1;
  return vLFSR =  (vLFSR >> 1) | (bit << 15);
}*/

/*
  This is algorithm No. 3, reviewed in:
  https://www.codeproject.com/Articles/69941/Best-Square-Root-Method-Algorithm-Function-Precisi
*/

// sqrtf - Not very accurate. Need to compare it agains the newton-raphson
/*float _sqrtf(const float x)
{
  union
  {
    int i;
    float x;
  } u;

  u.x = x;
  u.i = (1<<29) + (u.i >> 1) - (1<<22);
  return u.x;
}*/
}
