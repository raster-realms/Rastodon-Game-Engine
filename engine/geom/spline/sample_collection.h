#ifndef ENGINE_GEOM_SPLINE_SAMPLE_COLLECTION_H_
#define ENGINE_GEOM_SPLINE_SAMPLE_COLLECTION_H_

#include "../../structs/list.h"
#include "./spline.h"

namespace geom {
namespace spline {

enum class SampleMode : uint32
{
  DEFAULT = 0,
  UNIFORM = 1,
  OPTIMIZED = 2,
};

class sample_collection
{
public:
  sample_collection();

  int length() const;
  bool has_samples() const;

  void get_sampling_values(double percent,
                           int& sample_index,
                           double& lerp) const;

  math::vec3 evaluate_position(double percent) const;
  spline_sample evaluate(double percent) const;
  void evaluate(double percent, spline_sample& result) const;

  double project(const math::vec3& world_point,
                 int subdivide = 4,
                 double from = 0.0,
                 double to = 1.0) const;

  float calculate_length(double from = 0.0, double to = 1.0) const;
  double travel(double start,
                float distance,
                float& moved,
                Direction direction) const;

  SampleMode sample_mode;
  structs::list<spline_sample> samples;
  structs::list<int> optimized_indices;
};

} // namespace spline
} // namespace geom

#endif
