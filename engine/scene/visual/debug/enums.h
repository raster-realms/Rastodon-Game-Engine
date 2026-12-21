#ifndef ENGINE_SCENE_VISUAL_DEBUG_ENUMS_H_
#define ENGINE_SCENE_VISUAL_DEBUG_ENUMS_H_

#include "../../../ext.h"

namespace scene { namespace visual { namespace debug {

  enum class debug_type
  {
      BOX =0
    , EMPTY =1
    , frustrum =2
    , line =3
    , POINT =4
    , triangle =5

    , NUM_DEBUGS =6
  };

  enum class debug_draw_flags : uint32
  {
    NONE = 0,
    NO_SELECTION_TINT = 1u << 0,
    NO_GPU_PICK = 1u << 1,
    GRID_BACKGROUND = 1u << 2,
  };

  inline constexpr debug_draw_flags
  operator|(const debug_draw_flags a, const debug_draw_flags b)
  {
    return (debug_draw_flags)((uint32)a | (uint32)b);
  }

  inline debug_draw_flags&
  operator|=(debug_draw_flags& a, const debug_draw_flags b)
  {
    a = a | b;
    return a;
  }

  inline bool
  has_debug_draw_flag(const debug_draw_flags flags, const debug_draw_flags flag)
  {
    return ((uint32)flags & (uint32)flag) != 0;
  }

  constexpr debug_draw_flags DEBUG_DRAW_DECORATIVE =
    (debug_draw_flags)((uint32)debug_draw_flags::NO_SELECTION_TINT |
                       (uint32)debug_draw_flags::NO_GPU_PICK);

  constexpr debug_draw_flags DEBUG_DRAW_GRID =
    (debug_draw_flags)((uint32)debug_draw_flags::NO_SELECTION_TINT |
                       (uint32)debug_draw_flags::NO_GPU_PICK |
                       (uint32)debug_draw_flags::GRID_BACKGROUND);

} } }
#endif