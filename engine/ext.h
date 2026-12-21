#ifndef ENGINE_EXT_H_
#define ENGINE_EXT_H_

// #include "./macros.h"
#include <stdlib.h>
#if ENV_PLATF == cENV_WIN
#include <cstddef>
#endif

typedef signed char int8;
typedef signed short int16;
typedef signed int int32;
typedef unsigned char uint8;
typedef unsigned char byte;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef long long int64;
typedef unsigned long long uint64;

typedef double real;

typedef uint64 _size;

static const _size cNPOS = -1;    //= max uint64
static const uint32 cNPOS32 = -1; //= max uint32

// combine four uint8 into an int
#define FOURCC(str)                                                            \
  uint32(((uint8*)(str))[0] | (((uint8*)(str))[1] << 8) |                      \
         (((uint8*)(str))[2] << 16) | (((uint8*)(str))[3] << 24))
#define FOURCC64(str)                                                          \
  uint64(((uint16*)(str))[0] | (((uint16*)(str))[1] << 16) |                   \
         (((uint16*)(str))[2] << 32) | (((uint16*)(str))[3] << 48))

inline void
init_size_arr(_size arr[], _size siz)
{
  for (int ai = 0; ai < siz; ai++)
    arr[ai] = cNPOS;
}

/*inline bool is_flag_set(_size flagarr, _size testflag)
{
  uint8 pos_= 0;
  for(pos_= 0; pos_ < sizeof(_size); pos_++)
  {
    if( (_size)1 << pos_ == testflag) { break; }
  }
  return ((flagarr & testflag) >> pos_) == 1;
}*/

#endif