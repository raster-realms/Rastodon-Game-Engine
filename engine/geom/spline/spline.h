#ifndef ENGINE_GEOM_SPLINE_SPLINE_H_
#define ENGINE_GEOM_SPLINE_SPLINE_H_

#include "../../structs/list.h"
#include "./spline_types.h"

namespace geom {
namespace spline {

class spline_curve
{
public:
  static void format_from_to(double& from,
                             double& to,
                             bool prevent_invert = true);

  spline_curve();
  spline_curve(CurveType curve_type, int rate = 10);

  bool is_closed() const;
  double move_step() const;
  int iterations() const;

  float calculate_length(double from = 0.0,
                         double to = 1.0,
                         double resolution = 1.0) const;
  double project(const math::vec3& position,
                 int subdivisions = 4,
                 double from = 0.0,
                 double to = 1.0) const;
  double get_point_percent(int point_index) const;

  math::vec3 evaluate_position(double percent) const;
  void evaluate_position(double percent, math::vec3& position) const;
  void evaluate_tangent(double percent, math::vec3& tangent) const;
  void evaluate_position_and_tangent(double percent,
                                     math::vec3& position,
                                     math::vec3& tangent) const;
  spline_sample evaluate(double percent) const;
  void evaluate(double percent, spline_sample& sample) const;
  void evaluate(int point_index, spline_sample& sample) const;

  double travel(double start,
                float distance,
                float& moved,
                Direction direction) const;
  double travel(double start,
                float distance,
                Direction direction = Direction::DIR_FORWARD) const;

  void close_curve();
  void break_curve(int at = 0);
  void cat_to_bezier_tangents();

public:
  bool linear_average_direction;
  int sample_rate;
  float knot_parametrization;
  CurveType type;
  bool closed;
  structs::list<spline_point> points;

private:
  double get_closest_point(int iterations,
                           const math::vec3& point,
                           double start,
                           double end,
                           int slices) const;

  void calculate_position(math::vec3& position,
                          double percent,
                          int point_index) const;
  void calculate_tangent(math::vec3& tangent,
                         double percent,
                         int point_index) const;
  void calculate_position_and_tangent(double percent,
                                      int point_index,
                                      math::vec3& position,
                                      math::vec3& tangent) const;

  void calculate_linear_position(math::vec3& position, double t) const;
  void calculate_linear_tangent(math::vec3& tangent, double t) const;
  void calculate_bezier_position(math::vec3& position, double t, int i) const;
  void calculate_bezier_tangent(math::vec3& tangent, double t, int i) const;
  void calculate_b_spline_position(math::vec3& position, double time) const;
  void calculate_catmull_rom_components(double t) const;
  void calculate_catmull_rom_position(double t, math::vec3& position) const;
  void calculate_catmull_rom_tangent(double t, math::vec3& tangent) const;
  void calculate_catmull_rom_position_fast(math::vec3& position,
                                           double t) const;
  void calculate_catmull_rom_tangent_fast(math::vec3& tangent, double t) const;
  void compute_cat_points(int i) const;
  float get_interval(const math::vec3& a, const math::vec3& b) const;

  mutable math::vec3 m_cat_p[4];
  mutable math::vec3 m_a1;
  mutable math::vec3 m_a2;
  mutable math::vec3 m_a3;
  mutable math::vec3 m_b1;
  mutable math::vec3 m_b2;
  mutable float m_t1;
  mutable float m_t2;
  mutable float m_t3;
};

} // namespace spline
} // namespace geom

#endif
