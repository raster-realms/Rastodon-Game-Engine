#ifndef ENGINE_GEOM_SPLINE_SPLINE_CTL_H_
#define ENGINE_GEOM_SPLINE_SPLINE_CTL_H_

#include "../../data/objects/components.h"
#include "./spline_computer.h"

namespace geom {
namespace spline {

enum class SplineHandleSelection : int32
{
  NONE = -1,
  POSITION = 0,
  TANGENT = 1,
  TANGENT2 = 2,
};

class spline_ctl : public data::component
{
public:
  spline_ctl();
  spline_ctl(const spline_ctl& orig);
  virtual ~spline_ctl();

  mCLONEABLE(geom::spline::spline_ctl);

  virtual void init();
  virtual void update(const float dt);
  virtual void paused_update();

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  void sync_transform();
  void rebuild();
  void debug_draw() const;
  int add_point_at_end();

  spline_computer computer;
  bool edit_mode;
  bool show_debug;
  int selected_point;
  SplineHandleSelection selected_handle;
  math::vec4 path_color;

  static spline_ctl* create_default();
};

} // namespace spline
} // namespace geom

#endif
