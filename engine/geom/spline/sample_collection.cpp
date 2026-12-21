#include "./sample_collection.h"

#include "./spline_math.h"

namespace geom {
namespace spline {

sample_collection::sample_collection()
  : sample_mode(SampleMode::DEFAULT)
{}

int
sample_collection::length() const
{
  return samples.size();
}

bool
sample_collection::has_samples() const
{
  return samples.size() > 0;
}

void
sample_collection::get_sampling_values(double percent,
                                       int& sample_index,
                                       double& lerp) const
{
  lerp = 0.0;
  if (sample_mode == SampleMode::OPTIMIZED && optimized_indices.size() > 0) {
    const double index_value =
      percent * (optimized_indices.size() - 1);
    const int index = dmath::floor_int(index_value);
    sample_index = optimized_indices[index];
    double lerp_percent = 0.0;
    if (index < optimized_indices.size() - 1) {
      const double index_lerp = index_value - index;
      const double sample_index_percent =
        (double)index / (optimized_indices.size() - 1);
      const double next_sample_index_percent =
        (double)(index + 1) / (optimized_indices.size() - 1);
      lerp_percent = dmath::lerp(
        sample_index_percent, next_sample_index_percent, index_lerp);
    }
    if (sample_index < samples.size() - 1) {
      lerp = dmath::inverse_lerp(samples[sample_index].percent,
                                 samples[sample_index + 1].percent,
                                 lerp_percent);
    }
    return;
  }

  if (samples.size() <= 1) {
    sample_index = 0;
    return;
  }
  sample_index = dmath::floor_int(percent * (samples.size() - 1));
  lerp = (samples.size() - 1) * percent - sample_index;
}

math::vec3
sample_collection::evaluate_position(double percent) const
{
  if (!has_samples()) {
    return cVEC_ZERO;
  }
  int index = 0;
  double lerp_val = 0.0;
  get_sampling_values(percent, index, lerp_val);
  if (lerp_val > 0.0 && index < samples.size() - 1) {
    return samples[index].position.lerp(samples[index + 1].position, (float)lerp_val);
  }
  return samples[index].position;
}

spline_sample
sample_collection::evaluate(double percent) const
{
  spline_sample result;
  evaluate(percent, result);
  return result;
}

void
sample_collection::evaluate(double percent, spline_sample& result) const
{
  if (!has_samples()) {
    result = spline_sample();
    return;
  }
  int index = 0;
  double lerp_val = 0.0;
  get_sampling_values(percent, index, lerp_val);
  if (lerp_val > 0.0 && index < samples.size() - 1) {
    spline_sample::lerp(samples[index], samples[index + 1], lerp_val, result);
  } else {
    result.fast_copy(samples[index]);
  }
}

double
sample_collection::project(const math::vec3& world_point,
                           int subdivide,
                           double from,
                           double to) const
{
  if (!has_samples()) {
    return 0.0;
  }
  spline_curve::format_from_to(from, to);

  int start_index = 0;
  int end_index = 0;
  if (sample_mode == SampleMode::DEFAULT) {
    start_index = dmath::floor_int((samples.size() - 1) * from);
    end_index = dmath::ceil_int((samples.size() - 1) * to);
  } else {
    double clip_from_lerp = 0.0;
    double clip_to_lerp = 0.0;
    get_sampling_values(from, start_index, clip_from_lerp);
    get_sampling_values(to, end_index, clip_to_lerp);
    if (clip_to_lerp > 0.0 && end_index < samples.size() - 1) {
      end_index++;
    }
  }

  double closest_percent = from;
  float closest_distance = 1e30f;
  const int coarse_stride = math::fmax(1, (end_index - start_index) / 16);
  for (int i = start_index; i <= end_index; i += coarse_stride) {
    const float dist = (world_point - samples[i].position).length2();
    if (dist < closest_distance) {
      closest_distance = dist;
      closest_percent = samples[i].percent;
    }
  }

  int best_index = start_index;
  for (int i = start_index; i < end_index; i++) {
    const math::vec3 projected =
      dmath::project_on_line(samples[i].position, samples[i + 1].position, world_point);
    const float dist = (world_point - projected).length2();
    if (dist < closest_distance) {
      closest_distance = dist;
      best_index = i;
      const math::vec3 seg = samples[i + 1].position - samples[i].position;
      const float seg_len2 = seg.length2();
      if (seg_len2 > 1e-12f) {
        const float seg_t = (projected - samples[i].position).dot(seg) / seg_len2;
        closest_percent = dmath::lerp(
          samples[i].percent, samples[i + 1].percent, seg_t);
      } else {
        closest_percent = samples[i].percent;
      }
    }
  }

  (void)subdivide;
  (void)best_index;
  return closest_percent;
}

float
sample_collection::calculate_length(double from, double to) const
{
  if (!has_samples()) {
    return 0.0f;
  }
  spline_curve::format_from_to(from, to);
  int start_index = dmath::floor_int((samples.size() - 1) * from);
  int end_index = dmath::ceil_int((samples.size() - 1) * to);
  float sum = 0.0f;
  for (int i = start_index; i < end_index; i++) {
    sum += (samples[i + 1].position - samples[i].position).length();
  }
  return sum;
}

double
sample_collection::travel(double start,
                          float distance,
                          float& moved,
                          Direction direction) const
{
  moved = 0.0f;
  if (!has_samples()) {
    return 0.0;
  }
  if (direction == Direction::DIR_FORWARD && start >= 1.0) {
    return 1.0;
  }
  if (direction == Direction::DIR_BACKWARD && start <= 0.0) {
    return 0.0;
  }
  if (distance == 0.0f) {
    return dmath::clamp01(start);
  }

  int start_index = 0;
  double lerp_val = 0.0;
  get_sampling_values(start, start_index, lerp_val);
  math::vec3 pos = evaluate_position(start);
  math::vec3 last_position = pos;
  double last_percent = start;
  int index = start_index;
  while (true) {
    if (direction == Direction::DIR_FORWARD) {
      if (index >= samples.size() - 1) {
        break;
      }
      index++;
    } else {
      if (index <= 0) {
        break;
      }
      index--;
    }
    pos = samples[index].position;
    const float last_distance = (pos - last_position).length();
    last_position = pos;
    moved += last_distance;
    if (moved >= distance) {
      const double percent = samples[index].percent;
      if (last_distance < 1e-6f) {
        return percent;
      }
      return dmath::lerp(
        last_percent, percent, 1.0 - (moved - distance) / last_distance);
    }
    last_percent = samples[index].percent;
  }
  return direction == Direction::DIR_FORWARD ? 1.0 : 0.0;
}

} // namespace spline
} // namespace geom
