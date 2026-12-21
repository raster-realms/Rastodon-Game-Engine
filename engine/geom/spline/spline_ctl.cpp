#include "./spline_ctl.h"

#include "../../data/objects/object.h"
#include "../../geom/transform.h"
#include "../../scene/scene.h"
#include "../../scene/visual/debug/functions.h"

namespace geom {
namespace spline {

spline_ctl::spline_ctl()
  : data::component((uint32)data::component_type::COMP_SPLINE)
  , edit_mode(false)
  , show_debug(true)
  , selected_point(-1)
  , selected_handle(SplineHandleSelection::NONE)
  , path_color(cCOLOR_GREEN)
{}

spline_ctl::spline_ctl(const spline_ctl& orig)
  : data::component(orig)
  , computer(orig.computer)
  , edit_mode(orig.edit_mode)
  , show_debug(orig.show_debug)
  , selected_point(orig.selected_point)
  , selected_handle(orig.selected_handle)
  , path_color(orig.path_color)
{
  ctx = NULL;
}

spline_ctl::~spline_ctl() {}

spline_ctl*
spline_ctl::create_default()
{
  spline_ctl* ctl = new spline_ctl();
  ctl->computer.curve.type = CurveType::BEZIER;
  ctl->computer.curve.sample_rate = 10;
  ctl->computer.curve.points.push_back(
    spline_point(math::vec3(-2.0f, 0.0f, 0.0f), math::vec3(-2.5f, 0.0f, 0.0f)));
  ctl->computer.curve.points.push_back(
    spline_point(math::vec3(0.0f, 0.0f, 0.0f), math::vec3(-0.5f, 0.0f, 0.0f)));
  ctl->computer.curve.points.push_back(
    spline_point(math::vec3(2.0f, 0.0f, 0.0f), math::vec3(1.5f, 0.0f, 0.0f)));
  ctl->computer.is_dirty = true;
  return ctl;
}

void
spline_ctl::init()
{
  sync_transform();
  rebuild();
}

void
spline_ctl::update(const float dt)
{
  (void)dt;
  sync_transform();
  if (computer.is_dirty) {
    rebuild();
  }
}

void
spline_ctl::paused_update()
{
  sync_transform();
  if (computer.is_dirty) {
    rebuild();
  }
  debug_draw();
}

void
spline_ctl::sync_transform()
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return;
  }
  computer.set_transform(ctx->transform()->world());
}

void
spline_ctl::rebuild()
{
  sync_transform();
  if (computer.curve.type == CurveType::BEZIER) {
    for (int i = 0; i < computer.curve.points.size(); i++) {
      spline_point& pt = computer.curve.points[i];
      const math::vec3* prev_pos =
        i > 0 ? &computer.curve.points[i - 1].position : NULL;
      const math::vec3* next_pos =
        i + 1 < computer.curve.points.size()
          ? &computer.curve.points[i + 1].position
          : NULL;

      const float in_len2 = (pt.tangent - pt.position).length2();
      const float out_len2 = (pt.tangent2 - pt.position).length2();
      if (in_len2 < 1e-6f && out_len2 < 1e-6f) {
        math::vec3 dir(1.0f, 0.0f, 0.0f);
        if (prev_pos != NULL && next_pos != NULL) {
          dir = (*next_pos - *prev_pos).normal();
        } else if (next_pos != NULL) {
          dir = (*next_pos - pt.position).normal();
        } else if (prev_pos != NULL) {
          dir = (pt.position - *prev_pos).normal();
        }
        pt.set_tangent_position(pt.position - dir * 0.5f);
      } else if (pt.handle_type == HandleType::SMOOTH_MIRRORED && in_len2 > 1e-6f &&
                 out_len2 > 1e-6f) {
        const math::vec3 in_dir = (pt.tangent - pt.position).normal();
        const math::vec3 out_dir = (pt.tangent2 - pt.position).normal();
        if (in_dir.dot(out_dir) > 0.1f) {
          pt.tangent2 = pt.position + (pt.position - pt.tangent);
        }
      }
    }
  }
  computer.rebuild(true);
}

int
spline_ctl::add_point_at_end()
{
  sync_transform();
  spline_point pt;
  const int index = computer.curve.points.size();
  if (computer.curve.points.size() > 0) {
    const spline_sample end_sample = computer.evaluate(1.0);
    math::vec3 forward = end_sample.forward;
    if (forward.length2() < 1e-6f) {
      forward = math::vec3(1.0f, 0.0f, 0.0f);
    } else {
      forward = forward.normal();
    }
    const math::vec3 new_world = end_sample.position + forward;
    pt.position = new_world;
    pt.tangent = new_world - forward * 0.5f;
    pt.tangent2 = new_world + forward * 0.5f;
  } else if (ctx != NULL && ctx->transform().ref() != NULL) {
    const math::vec3 origin = ctx->transform()->world().pos();
    pt.position = origin;
    pt.tangent = origin + math::vec3(-0.5f, 0.0f, 0.0f);
    pt.tangent2 = origin + math::vec3(0.5f, 0.0f, 0.0f);
  }

  if (ctx != NULL && ctx->transform().ref() != NULL &&
      computer.space == SplineSpace::LOCAL) {
    const math::basis& world = ctx->transform()->world();
    pt.position = pt.position / world;
    pt.tangent = pt.tangent / world;
    pt.tangent2 = pt.tangent2 / world;
  }

  computer.insert_point(index, pt, true);
  selected_point = index;
  selected_handle = SplineHandleSelection::POSITION;
  return index;
}

namespace {

static float
world_debug_radius(::scene::camera* cam, const math::vec3& pos, const float scale)
{
  const float base = 0.08f;
  if (cam == NULL) {
    return base * scale;
  }
  const float dist = (pos - cam->pos()).length();
  return math::fmax(base, dist * 0.02f) * scale;
}

static void
draw_grab_sphere(const math::vec3& pos,
                 const float radius,
                 const math::vec4& color,
                 const bool selected)
{
  math::basis bas;
  bas.identity();
  bas.set_pos(pos);
  const float r = selected ? radius * 1.3f : radius;
  ::scene::visual::debug::draw_sphere(bas, r, 12, 2.0f, true, color);
  if (selected) {
    ::scene::visual::debug::draw_box(bas, 2.5f, true, color);
  }
}

} // namespace

void
spline_ctl::debug_draw() const
{
  if (computer.curve.points.size() == 0) {
    return;
  }

  ::scene::camera* cam = NULL;
  if (::scene::scene::active_scene != NULL) {
    cam = ::scene::scene::active_scene->active_camera;
  }

  const math::vec4 curve_color(path_color.x, path_color.y, path_color.z, 1.0f);
  const int steps = math::fmax(computer.curve.iterations(), 2);
  math::vec3 last_pt = computer.evaluate_position(0.0);
  for (int i = 1; i < steps; i++) {
    const double t = (double)i / (steps - 1);
    const math::vec3 pt = computer.evaluate_position(t);
    ::scene::visual::debug::draw_line(
      last_pt, pt, 3.5f, false, curve_color, ::scene::visual::debug::DEBUG_DRAW_DECORATIVE);
    ::scene::visual::debug::draw_line(
      last_pt, pt, 5.5f, true, curve_color, ::scene::visual::debug::DEBUG_DRAW_DECORATIVE);
    ::scene::visual::debug::draw_line(
      last_pt, pt, 7.5f, true, curve_color, ::scene::visual::debug::DEBUG_DRAW_DECORATIVE);
    last_pt = pt;
  }

  if (!show_debug) {
    return;
  }

  structs::list<spline_point> world_points;
  computer.get_world_points(world_points);
  for (int i = 0; i < world_points.size(); i++) {
    const spline_point& pt = world_points[i];
    const bool point_selected = edit_mode && selected_point == i;
    const bool pos_selected =
      point_selected &&
      selected_handle == SplineHandleSelection::POSITION;
    const bool tan_selected =
      point_selected && selected_handle == SplineHandleSelection::TANGENT;
    const bool tan2_selected =
      point_selected && selected_handle == SplineHandleSelection::TANGENT2;

    const math::vec4 point_color = pos_selected ? cCOLOR_RED : cCOLOR_GREEN;
    const float point_radius = world_debug_radius(cam, pt.position, 1.0f);
    draw_grab_sphere(pt.position, point_radius, point_color, pos_selected);

    if (computer.curve.type == CurveType::BEZIER) {
      const math::vec4 tan_color =
        tan_selected ? math::vec4(1.0f, 1.0f, 0.0f, 1.0f)
                     : math::vec4(0.0f, 1.0f, 1.0f, 1.0f);
      const math::vec4 tan2_color =
        tan2_selected ? math::vec4(1.0f, 1.0f, 0.0f, 1.0f)
                      : math::vec4(0.3f, 0.5f, 1.0f, 1.0f);
      const float handle_radius = point_radius * 0.65f;

      ::scene::visual::debug::draw_line(
        pt.position, pt.tangent, 2.0f, true, tan_color,
        ::scene::visual::debug::DEBUG_DRAW_DECORATIVE);
      ::scene::visual::debug::draw_line(
        pt.position, pt.tangent2, 2.0f, true, tan2_color,
        ::scene::visual::debug::DEBUG_DRAW_DECORATIVE);
      draw_grab_sphere(pt.tangent, handle_radius, tan_color, tan_selected);
      draw_grab_sphere(pt.tangent2, handle_radius, tan2_color, tan2_selected);
    }
  }
}

void
spline_ctl::to_json(data::json::object* changes_obj)
{
  data::json::object& obj = (*changes_obj);
  obj["curve_type"] = data::json::value((int)computer.curve.type);
  obj["sample_rate"] = data::json::value(computer.curve.sample_rate);
  obj["closed"] = data::json::value(computer.curve.closed);
  obj["knot_param"] = data::json::value(computer.curve.knot_parametrization);
  obj["space"] = data::json::value((int)computer.space);
  obj["sample_mode"] = data::json::value((int)computer.sample_mode);
  obj["edit_mode"] = data::json::value(edit_mode);
  obj["show_debug"] = data::json::value(show_debug);
  obj["path_color_r"] = data::json::value(path_color.x);
  obj["path_color_g"] = data::json::value(path_color.y);
  obj["path_color_b"] = data::json::value(path_color.z);
  obj["path_color_a"] = data::json::value(path_color.w);

  data::json::array points_arr;
  for (int i = 0; i < computer.curve.points.size(); i++) {
    const spline_point& pt = computer.curve.points[i];
    data::json::object pt_obj;
    pt_obj["px"] = data::json::value(pt.position.x);
    pt_obj["py"] = data::json::value(pt.position.y);
    pt_obj["pz"] = data::json::value(pt.position.z);
    pt_obj["tx"] = data::json::value(pt.tangent.x);
    pt_obj["ty"] = data::json::value(pt.tangent.y);
    pt_obj["tz"] = data::json::value(pt.tangent.z);
    pt_obj["t2x"] = data::json::value(pt.tangent2.x);
    pt_obj["t2y"] = data::json::value(pt.tangent2.y);
    pt_obj["t2z"] = data::json::value(pt.tangent2.z);
    pt_obj["handle"] = data::json::value((int)pt.handle_type);
    points_arr.push(data::json::value(pt_obj));
  }
  obj["points"] = data::json::value(points_arr);
}

void
spline_ctl::from_json(data::json::object* changes_obj)
{
  data::json::object& obj = (*changes_obj);
  if (obj["curve_type"].type() == data::json::value::TYPE_NUMBER) {
    computer.curve.type = (CurveType)(int)obj["curve_type"].unwrap<double>();
  }
  if (obj["sample_rate"].type() == data::json::value::TYPE_NUMBER) {
    computer.curve.sample_rate = (int)obj["sample_rate"].unwrap<double>();
  }
  if (obj["closed"].type() == data::json::value::TYPE_BOOLEAN) {
    computer.curve.closed = obj["closed"].unwrap<bool>();
  }
  if (obj["knot_param"].type() == data::json::value::TYPE_NUMBER) {
    computer.curve.knot_parametrization = (float)obj["knot_param"].unwrap<double>();
  }
  if (obj["space"].type() == data::json::value::TYPE_NUMBER) {
    computer.space = (SplineSpace)(int)obj["space"].unwrap<double>();
  }
  if (obj["sample_mode"].type() == data::json::value::TYPE_NUMBER) {
    computer.sample_mode = (SampleMode)(int)obj["sample_mode"].unwrap<double>();
  }
  if (obj["edit_mode"].type() == data::json::value::TYPE_BOOLEAN) {
    edit_mode = obj["edit_mode"].unwrap<bool>();
  }
  if (obj["show_debug"].type() == data::json::value::TYPE_BOOLEAN) {
    show_debug = obj["show_debug"].unwrap<bool>();
  }
  if (obj["path_color_r"].type() == data::json::value::TYPE_NUMBER) {
    path_color.x = (float)obj["path_color_r"].unwrap<double>();
  }
  if (obj["path_color_g"].type() == data::json::value::TYPE_NUMBER) {
    path_color.y = (float)obj["path_color_g"].unwrap<double>();
  }
  if (obj["path_color_b"].type() == data::json::value::TYPE_NUMBER) {
    path_color.z = (float)obj["path_color_b"].unwrap<double>();
  }
  if (obj["path_color_a"].type() == data::json::value::TYPE_NUMBER) {
    path_color.w = (float)obj["path_color_a"].unwrap<double>();
  }

  if (obj["points"].type() == data::json::value::TYPE_ARRAY) {
    computer.curve.points.clear();
    const data::json::array& points_arr = obj["points"].unwrap<data::json::array>();
    for (int i = 0; i < points_arr.size(); i++) {
      if (points_arr[i].type() != data::json::value::TYPE_OBJECT) {
        continue;
      }
      const data::json::object& pt_obj = points_arr[i].unwrap<data::json::object>();
      spline_point pt;
      pt.position.x = (float)pt_obj["px"].unwrap<double>();
      pt.position.y = (float)pt_obj["py"].unwrap<double>();
      pt.position.z = (float)pt_obj["pz"].unwrap<double>();
      pt.tangent.x = (float)pt_obj["tx"].unwrap<double>();
      pt.tangent.y = (float)pt_obj["ty"].unwrap<double>();
      pt.tangent.z = (float)pt_obj["tz"].unwrap<double>();
      pt.tangent2.x = (float)pt_obj["t2x"].unwrap<double>();
      pt.tangent2.y = (float)pt_obj["t2y"].unwrap<double>();
      pt.tangent2.z = (float)pt_obj["t2z"].unwrap<double>();
      if (pt_obj["handle"].type() == data::json::value::TYPE_NUMBER) {
        pt.handle_type = (HandleType)(int)pt_obj["handle"].unwrap<double>();
      }
      computer.curve.points.push_back(pt);
    }
  }
  computer.is_dirty = true;
  rebuild();
}

} // namespace spline
} // namespace geom
