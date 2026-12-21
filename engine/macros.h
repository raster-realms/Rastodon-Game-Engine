#ifndef MACROS_H_
#define MACROS_H_

#include <signal.h>

#include "./conf.h"

#include "./constants.h"
#include "./platf/functions.h"

#if ENV_PLATF == cENV_ANDROID
#define mLOG(typ, ...)
// #elif ENV_PLATF == cENV_WEB
// #define mLOG(...) {char outp[256]; platf::sprintf(outp, __VA_ARGS__);
// platf::log(outp);}
#else
#define mLOG(typ, ...)                                                         \
  {                                                                            \
    char outp[256];                                                            \
    platf::snprintf(outp, 256, __VA_ARGS__);                                  \
    platf::log(outp, typ);                                                     \
  }
#endif

// DEBUGGING
#ifdef ENV_MODE_DEBUG

// #define DEBUG_NEW new(__FILE__, __LINE__)
// #define new DEBUG_NEW

#if ENV_PLATF == cENV_LINUX
#define mDEBUGBREAK() raise(SIGTRAP);
#elif ENV_PLATF == cENV_WIN
#include <crtdbg.h>
#define mDEBUGBREAK() _CrtDbgBreak();
#else
#define mDEBUGBREAK()
#endif

// #define LOG_EVENT(message) mLOG(platf::log_type::NOTICE, "%s:\n  %s:%d\n
// %s\n", message, __FILE__, __LINE__, __FUNCTION__);

#define ASSERT(expr)                                                           \
  if (expr) {                                                                  \
  } else {                                                                     \
    mLOG(platf::log_type::FATAL,                                               \
         "ASSERT:\n  %s:%d\n  %s => %s\n",                                     \
         __FILE__,                                                             \
         __LINE__,                                                             \
         __FUNCTION__,                                                         \
         #expr);                                                               \
    mDEBUGBREAK();                                                             \
  }

#define mLOG_FATAL(...)                                                        \
  {                                                                            \
    mLOG(platf::log_type::FATAL, __VA_ARGS__);                                 \
    mLOG(platf::log_type::NOTICE,                                              \
         "FATAL ON: \n  %s:%d\n  %s\n",                                        \
         __FILE__,                                                             \
         __LINE__,                                                             \
         __FUNCTION__);                                                        \
    mDEBUGBREAK();                                                             \
  }

#define mLOG_ERROR(...)                                                        \
  {                                                                            \
    mLOG(platf::log_type::ERROR, __VA_ARGS__);                                 \
    mLOG(platf::log_type::NOTICE,                                              \
         "ERROR ON: \n  %s:%d\n  %s\n",                                        \
         __FILE__,                                                             \
         __LINE__,                                                             \
         __FUNCTION__);                                                        \
    mDEBUGBREAK();                                                             \
  }

#define ONLY_DEBUG(expr) expr
#else

// #define LOG_POS(message)

#define ASSERT(expr)

#define mLOG_FATAL(...) mLOG(platf::log_type::FATAL, __VA_ARGS__);
#define mLOG_ERROR(...) mLOG(platf::log_type::ERROR, __VA_ARGS__);

#define ONLY_DEBUG(expr)

#endif

// delete macros
#define mSAFE_DELETE(a)                                                        \
  if (a != NULL) {                                                             \
    delete a;                                                                  \
    a = NULL;                                                                  \
  }
#define mSAFE_DELETE_ARR(a)                                                    \
  if (a != NULL) {                                                             \
    delete[] a;                                                                \
    a = NULL;                                                                  \
  }

// count the number of elements in an array
#define mLEN(arr) (sizeof(arr) / sizeof(arr[0]))

// env safe casts
#define mSTAT_CAST(to, targ) (static_cast<to>(targ))
#define mDYN_CAST(to, targ) (dynamic_cast<to>(targ))

// cloning cheats
#define mCLONEABLE_BASE(Type) virtual Type* clone() const = 0;
#define mCLONEABLE(Type)                                                       \
  virtual Type* clone() const                                                  \
  {                                                                            \
    return new Type(*this);                                                    \
  }
/*
#define mCLONEABLE_EXT(Type, BaseType) \
  virtual BaseType* clone() const \
  { \
    return new Type(*this); \
  }
*/
#define mCLONEABLE_NULL(Type)                                                  \
  virtual Type* clone() const                                                  \
  {                                                                            \
    return NULL;                                                               \
  }

// class utils
#define mCLASS_ID(id)                                                          \
  virtual inline const _size class_id() const                                  \
  {                                                                            \
    return id;                                                                 \
  }

// memory
#define mOPERATOR_NEW_INLINE(typename, allocator)                              \
  inline void* operator new(size_t size)                                       \
  {                                                                            \
    ASSERT(false); /*check the size */                                         \
    allocator->allocate(size);                                                 \
  }
#define mOPERATOR_DELETE_INLINE(typename, allocator)                           \
  inline void operator delete(void* p)                                         \
  {                                                                            \
    allocator->deallocate(p, sizeof(typename))                                 \
  }

// bit operations

// you can use 1<<pos, in the place of the second argument as well
#define mCHECK_BIT(var, testvar) ((var)&testvar)

#endif