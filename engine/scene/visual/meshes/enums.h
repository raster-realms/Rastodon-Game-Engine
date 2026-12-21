#ifndef ENGINE_SCENE_VISUAL_ENUMS_H_
#define ENGINE_SCENE_VISUAL_ENUMS_H_

namespace scene { namespace visual {

  enum class primitives_type
  {
      PRIMIT_LINES
    , PRIMIT_LINESTRIPS
    , PRIMIT_POLYGONS
    , PRIMIT_POLYLIST
    , PRIMIT_TRIANGLES
    , PRIMIT_TRIFANS
    , PRIMIT_TRISTRIPS
  };

  enum class semantic_type
  {
      SEMANT_POSITION
    , SEMANT_NORMAL
    , SEMANT_UV
    , SEMANT_COLOR
  };

} }
#endif