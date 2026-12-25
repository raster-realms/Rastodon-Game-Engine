#ifndef REND_FORMAT_H_
#define REND_FORMAT_H_

#include "engine/platf.h"

namespace rend {

inline int depth_internal_format()
{
  return 0x1902;
}

inline int depth_component_format()
{
  return 0x1902;
}

inline int depth_type_unsigned_short()
{
  return 0x1403;
}

inline int clamp_to_edge()
{
  return 0x812F;
}

inline int linear_filter()
{
  return 0x2601;
}

}

#endif
