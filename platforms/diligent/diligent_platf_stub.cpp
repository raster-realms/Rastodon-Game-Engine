#include "engine/platf/functions.h"

#include <cstdio>
#include <cstdarg>

namespace platf {

void
log(const char* message, log_type)
{
  if (message != NULL) {
    printf("%s\n", message);
  }
}

void
snprintf(char* str, uint32 size, const char* format, ...)
{
  va_list args;
  va_start(args, format);
#if defined(_WIN32)
  _vsnprintf_s(str, size, _TRUNCATE, format, args);
#else
  vsnprintf(str, size, format, args);
#endif
  va_end(args);
}

}
