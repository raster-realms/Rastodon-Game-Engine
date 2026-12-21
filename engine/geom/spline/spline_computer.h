#ifndef ENGINE_GEOM_SPLINE_SPLINE_COMPUTER_H_
#define ENGINE_GEOM_SPLINE_SPLINE_COMPUTER_H_

#include "../../math/basis.h"
#include "./sample_collection.h"
#include "./spline.h"

namespace geom {
namespace spline {

enum class SplineSpace : uint32
{
  LOCAL = 0,
  WORLD = 1,
};

enum class EvaluateMode : uint32
{
  CACHED = 0,
  CALCULATE = 1,
};

class spline_computer
{
public:
  spline_computer();

  void set_transform(const math::basis& world_basis);
  const math::basis& world_basis() const;

  void set_points(const structs::list<spline_point>& pts, bool rebuild = true);
  void get_points(structs::list<spline_point>& out_points) const;
  void get_world_points(structs::list<spline_point>& out_points) const;
  void set_point(int index, const spline_point& point, bool rebuild = true);
  void set_world_point(int index,
                       const spline_point& point,
                       bool rebuild = true);
  void insert_point(int index, const spline_point& point, bool rebuild = true);
  void remove_point(int index, bool rebuild = true);

  void rebuild(bool force = false);

  spline_sample evaluate(double percent) const;
  math::vec3 evaluate_position(double percent) const;
  double project(const math::vec3& world_point,
                 int subdivisions = 4,
                 double from = 0.0,
                 double to = 1.0) const;
  float calculate_length(double from = 0.0, double to = 1.0) const;
  double travel(double start,
                float distance,
                Direction direction = Direction::DIR_FORWARD) const;

  const sample_collection& samples() const;

  spline_curve curve;
  SplineSpace space;
  EvaluateMode evaluate_mode;
  SampleMode sample_mode;
  float optimize_angle_threshold;
  bool is_dirty;

private:
  math::vec3 to_world(const math::vec3& local) const;
  math::vec3 to_local(const math::vec3& world) const;
  spline_point transform_point_to_world(const spline_point& local) const;
  spline_point transform_point_to_local(const spline_point& world) const;
  void calculate_samples();
  void transform_samples();
  void build_optimized_indices();

  math::basis m_world;
  math::basis m_world_inv;
  structs::list<spline_sample> m_raw_samples;
  sample_collection m_sample_collection;
};

} // namespace spline
} // namespace geom

#endif
