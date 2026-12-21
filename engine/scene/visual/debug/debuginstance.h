#ifndef ENGINE_SCENE_VISUAL_DEBUG_DEBUGINSTANCE_H_
#define ENGINE_SCENE_VISUAL_DEBUG_DEBUGINSTANCE_H_

#include "../../../ext.h"
#include "../../../math.h"
#include "../../../platf.h"
#include "./debugdrawable.h"
#include "./enums.h"

#define DEBUG_INSTANCE_MAX_TRANSFORMS 5

namespace scene {
namespace visual {
namespace debug {

class debug_instance : public ::scene::visual::drawable_instance
{
public:
  static const uint32 MAX_TRANSFORMS;
  static debug_drawable* debugtype_to_base(const debug_type type);

  debug_instance();
  debug_instance(debug_type type, ::scene::visual::drawlist& drwlst);
  debug_instance(const debug_instance& orig);
  virtual ~debug_instance();

  // virtual void update(const float dt, const bool updateTransform=false);
  mCLONEABLE(::scene::visual::debug::debug_instance);

  virtual void on_instance_draw(::scene::visual::material* mat);

  math::vec4 line_color;
  int line_style;
  int line_width;
  // bool visible;

  // math::mat4 debug_transforms[DEBUG_INSTANCE_MAX_TRANSFORMS];

  debug_type kind;
};

} // namespace debug
} // namespace visual
} // namespace scene
#endif
