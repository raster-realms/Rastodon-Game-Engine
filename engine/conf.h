#ifndef CONF_H_
#define CONF_H_

#include "./constants.h"

#include <stdio.h>

// profiling, in every build but those of platforms that can't time their steps
// (ENV_NO_PROFILING); it costs nothing until it is switched on
// (profiling::enabled)
#if !defined(ENV_NO_PROFILING)
#define ENV_HAS_PROFILING
#ifdef ENV_MODE_DEBUG
#define ENV_ALLOW_PRECISE_TIMMING
#endif
#endif

#endif
