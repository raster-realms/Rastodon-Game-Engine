#ifndef ENGINE_DATA_OBJECTS_ENUMS_H_
#define ENGINE_DATA_OBJECTS_ENUMS_H_

#include "../../ext.h"

namespace data {

enum class g_type : uint32
{
  GTYPE_OBJECT = 0,
  GTYPE_OBJECT_LINK = 1,
  GTYPE_COUNT = 2,
};

enum class component_type : uint32
{
  // base
  COMP_GENERIC = 0,
  COMP_COLLIDER = 1,
  COMP_PHYS_BODY = 2,
  COMP_DRAWABLE_INST = 3,
  COMP_SCENE_NODE = 4,
  COMP_TRANSFORM = 5,
  // gameplay
  // 6 was the level context
  COMP_CAMERACTL = 7,
  COMP_PROPS_LIST = 8,
  COMP_CONTROLLER = 9,
  COMP_TRIGGER = 10,
  // fx
  COMP_LIGHTCTL = 11,
  COMP_DECALSPAWNER = 12,
  // sound
  COMP_SOUNDCTL = 13,
  COMP_SOUNDLISTENER = 14,
  // 15 was the path node
  // 16 was the prefab instance
  // armature controller
  COMP_ARMAT_JOINT_NODE = 17,
  // 18 was the level chunks' root node
  COMP_ANIMATOR = 19,

  COMP_TRAIL_RENDERER = 20,
  COMP_PARTICLE_EMITTER = 21,
  COMP_GI_PROBE_GRID = 22,
  COMP_OG_INST = 23,
  COMP_SPLINE = 24,
  COMP_PATH_FOLLOWER = 25,
  COMP_NAV_MESH = 26,
};

enum class object_query_type : uint32
{
  OBJQUERY_OBJONLY = 0,
  OBJQUERY_ARMATURE = 1,
  OBJQUERY_ARMATURE_JOINT = 2,
  // OBJQUERY_ANIMATIONS= 3
};

} // namespace data

#endif