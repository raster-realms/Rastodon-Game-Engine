#ifndef CONF_H_
#define CONF_H_

#include "./constants.h"

#include <stdio.h>

#if (ENV_PLATF == cENV_WIN)
#if defined(_WIN32)
#define ENV_ALLOW_BLINK
#elif defined(_WIN64)
#define ENV_ALLOW_BLINK
#endif
// #elif defined(__CYGWIN__) && !defined(_WIN32)
//     #define ENV_PLATF cENV_WIN
#elif defined(__ANDROID__)
#define ENV_PLATF cENV_ANDROID
#elif (ENV_PLATF == cENV_LINUX)
#ifdef __linux__

// #define ENV_ALLOW_JLIVE
#endif
#endif

#ifdef ENV_MODE_DEBUG
#if ENV_PLATF != cENV_WEB

#define ENV_ALLOW_PRECISE_TIMMING

#endif
#endif

// profiling, in every build but the web one; it costs nothing until it is
// switched on (profiling::enabled)
#if ENV_PLATF != cENV_WEB
#define ENV_HAS_PROFILING
#endif

#endif
