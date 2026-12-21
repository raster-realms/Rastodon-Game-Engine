#include "./spline.h"

#include "./spline_math.h"

namespace geom {
namespace spline {

spline_curve::spline_curve()
  : linear_average_direction(true)
  , sample_rate(10)
  , knot_parametrization(0.0f)
  , type(CurveType::BEZIER)
  , closed(false)
{}

spline_curve::spline_curve(CurveType curve_type, int rate)
  : linear_average_direction(true)
  , sample_rate(rate)
  , knot_parametrization(0.0f)
  , type(curve_type)
  , closed(false)
{}

bool
spline_curve::is_closed() const
{
  return closed && points.size() >= 3;
}

double
spline_curve::move_step() const
{
  if (type == CurveType::LINEAR) {
    if (points.size() <= 1) {
      return 1.0;
    }
    return 1.0 / (points.size() - 1);
  }
  const int it = iterations();
  if (it <= 1) {
    return 1.0;
  }
  return 1.0 / (it - 1);
}

int
spline_curve::iterations() const
{
  if (type == CurveType::LINEAR) {
    return closed ? points.size() + 1 : points.size();
  }
  const int segments = closed ? points.size() : points.size() - 1;
  if (segments <= 0) {
    return 0;
  }
  return sample_rate * segments - segments + 1;
}

float
spline_curve::calculate_length(double from, double to, double resolution) const
{
  if (points.size() == 0) {
    return 0.0f;
  }
  resolution = dmath::clamp01(resolution);
  if (resolution == 0.0) {
    return 0.0f;
  }
  from = dmath::clamp01(from);
  to = dmath::clamp01(to);
  if (to < from) {
    to = from;
  }
  double percent = from;
  math::vec3 last_pos;
  evaluate_position(percent, last_pos);
  float sum = 0.0f;
  while (true) {
    percent = dmath::move(percent, to, move_step() / resolution);
    math::vec3 pos;
    evaluate_position(percent, pos);
    sum += (pos - last_pos).length();
    last_pos = pos;
    if (percent == to) {
      break;
    }
  }
  return sum;
}

double
spline_curve::project(const math::vec3& position,
                      int subdivisions,
                      double from,
                      double to) const
{
  if (points.size() == 0) {
    return 0.0;
  }
  const int slices =
    math::fmax(iterations() / math::fmax((int)points.size(), 1), 10) * 5;
  if (is_closed() && from == 0.0 && to == 1.0) {
    const double closest =
      get_closest_point(subdivisions, position, from, to, slices);
    if (closest < move_step()) {
      const double next_closest =
        get_closest_point(subdivisions, position, 0.5, to, slices);
      if ((position - evaluate_position(next_closest)).length2() <
          (position - evaluate_position(closest)).length2()) {
        return next_closest;
      }
    }
    return closest;
  }
  return get_closest_point(subdivisions, position, from, to, slices);
}

double
spline_curve::get_point_percent(int point_index) const
{
  if (points.size() <= 1) {
    return 0.0;
  }
  if (closed) {
    return dmath::clamp01((double)point_index / points.size());
  }
  return dmath::clamp01((double)point_index / (points.size() - 1));
}

math::vec3
spline_curve::evaluate_position(double percent) const
{
  math::vec3 position;
  evaluate_position(percent, position);
  return position;
}

void
spline_curve::evaluate_position(double percent, math::vec3& position) const
{
  if (points.size() == 0) {
    position = cVEC_ZERO;
    return;
  }
  if (points.size() == 1) {
    position = points[0].position;
    return;
  }

  percent = dmath::clamp01(percent);
  double double_index = (points.size() - 1) * percent;
  if (closed) {
    double_index = points.size() * percent;
  }
  int point_index = dmath::floor_int(double_index);
  if (type == CurveType::BEZIER) {
    point_index = math::fmax(0, math::fmin(point_index, (int)points.size() - 1));
  }
  calculate_position(position, double_index - point_index, point_index);
}

void
spline_curve::evaluate_tangent(double percent, math::vec3& tangent) const
{
  if (points.size() < 2) {
    tangent = math::vec3(0.0f, 0.0f, 1.0f);
    return;
  }

  percent = dmath::clamp01(percent);
  double double_index = (points.size() - 1) * percent;
  if (closed) {
    double_index = points.size() * percent;
  }
  int point_index = dmath::floor_int(double_index);
  if (type == CurveType::BEZIER) {
    point_index = math::fmax(0, math::fmin(point_index, (int)points.size() - 1));
  }
  calculate_tangent(tangent, double_index - point_index, point_index);
}

void
spline_curve::evaluate_position_and_tangent(double percent,
                                            math::vec3& position,
                                            math::vec3& tangent) const
{
  if (points.size() == 0) {
    position = cVEC_ZERO;
    tangent = math::vec3(0.0f, 0.0f, 1.0f);
    return;
  }
  if (points.size() == 1) {
    position = points[0].position;
    tangent = math::vec3(0.0f, 0.0f, 1.0f);
    return;
  }

  percent = dmath::clamp01(percent);
  double double_index = (points.size() - 1) * percent;
  if (closed) {
    double_index = points.size() * percent;
  }
  int point_index = dmath::floor_int(double_index);
  if (type == CurveType::BEZIER) {
    point_index = math::fmax(0, math::fmin(point_index, (int)points.size() - 1));
  }
  calculate_position_and_tangent(
    double_index - point_index, point_index, position, tangent);
}

spline_sample
spline_curve::evaluate(double percent) const
{
  spline_sample result;
  evaluate(percent, result);
  return result;
}

void
spline_curve::evaluate(double percent, spline_sample& sample) const
{
  if (points.size() == 0) {
    sample = spline_sample();
    return;
  }
  percent = dmath::clamp01(percent);
  if (points.size() == 1) {
    sample.position = points[0].position;
    sample.up = points[0].normal;
    sample.forward = math::vec3(0.0f, 0.0f, 1.0f);
    sample.size = points[0].size;
    sample.color = points[0].color;
    sample.percent = percent;
    return;
  }

  double double_index = (points.size() - 1) * percent;
  if (closed) {
    double_index = points.size() * percent;
  }
  int from_index = dmath::floor_int(double_index);
  int to_index = from_index + 1;
  if (closed) {
    if (from_index >= (int)points.size() - 1) {
      from_index = (int)points.size() - 1;
    }
    if (to_index > (int)points.size() - 1) {
      to_index = 0;
    }
  } else {
    if (to_index > (int)points.size() - 1) {
      to_index = (int)points.size() - 1;
    }
  }
  const double get_percent = double_index - from_index;

  sample.percent = percent;
  const float value_interp = (float)get_percent;
  const float normal_interp = (float)get_percent;
  sample.size =
    points[from_index].size +
    (points[to_index].size - points[from_index].size) * value_interp;
  sample.color = points[from_index].color.lerp(points[to_index].color, value_interp);
  sample.up = dmath::slerp_vec3(
    points[from_index].normal, points[to_index].normal, normal_interp);

  evaluate_position_and_tangent(percent, sample.position, sample.forward);

  if (type == CurveType::B_SPLINE) {
    const double step = 1.0 / (iterations() - 1);
    if (percent <= 1.0 - step && percent >= step) {
      sample.forward =
        evaluate_position(percent + step) - evaluate_position(percent - step);
    } else {
      math::vec3 back = cVEC_ZERO;
      math::vec3 front = cVEC_ZERO;
      if (closed) {
        if (percent < step) {
          evaluate_position(1.0 - (step - percent), back);
        } else {
          evaluate_position(percent - step, back);
        }
        if (percent > 1.0 - step) {
          evaluate_position(step - (1.0 - percent), front);
        } else {
          evaluate_position(percent + step, front);
        }
        sample.forward = front - back;
      } else {
        evaluate_position(percent - step, back);
        back = sample.position - back;
        evaluate_position(percent + step, front);
        front = front - sample.position;
        sample.forward = dmath::slerp_vec3(
          front,
          back,
          back.length() / math::fmax(front.length(), 1e-6f));
      }
    }
  }

  sample.forward = sample.forward.normal();
}

void
spline_curve::evaluate(int point_index, spline_sample& sample) const
{
  evaluate(get_point_percent(point_index), sample);
}

double
spline_curve::travel(double start,
                     float distance,
                     float& moved,
                     Direction direction) const
{
  moved = 0.0f;
  if (points.size() <= 1) {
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

  math::vec3 pos;
  evaluate_position(start, pos);
  math::vec3 last_position = pos;
  double last_percent = start;
  const int i = iterations() - 1;
  int next_sample_index =
  direction == Direction::DIR_FORWARD ? dmath::ceil_int(start * i)
                                  : dmath::floor_int(start * i);
  float last_distance = 0.0f;
  double percent = start;
  while (true) {
    percent = (double)next_sample_index / i;
    pos = evaluate_position(percent);
    last_distance = (pos - last_position).length();
    last_position = pos;
    moved += last_distance;
    if (moved >= distance) {
      break;
    }
    last_percent = percent;
    if (direction == Direction::DIR_FORWARD) {
      if (next_sample_index == i) {
        break;
      }
      next_sample_index++;
    } else {
      if (next_sample_index == 0) {
        break;
      }
      next_sample_index--;
    }
  }
  if (last_distance < 1e-6f) {
    return percent;
  }
  return dmath::lerp(
    last_percent, percent, 1.0 - (moved - distance) / last_distance);
}

double
spline_curve::travel(double start, float distance, Direction direction) const
{
  float moved = 0.0f;
  return travel(start, distance, moved, direction);
}

void
spline_curve::close_curve()
{
  if (points.size() < 3) {
    return;
  }
  closed = true;
}

void
spline_curve::break_curve(int at)
{
  if (!closed || at >= (int)points.size() || at < 0) {
    return;
  }
  structs::list<spline_point> previous;
  previous.resize(points.size());
  for (int i = 0; i < (int)points.size(); i++) {
    previous[i] = points[i];
  }
  for (int i = at; i < (int)previous.size(); i++) {
    points[i - at] = previous[i];
  }
  for (int i = 0; i < at; i++) {
    points[(int)points.size() - at + i] = previous[i];
  }
  closed = false;
}

void
spline_curve::cat_to_bezier_tangents()
{
  switch (type) {
    case CurveType::LINEAR:
      for (int i = 0; i < (int)points.size(); i++) {
        points[i].handle_type = HandleType::BROKEN;
        points[i].set_tangent_position(points[i].position);
        points[i].set_tangent2_position(points[i].position);
      }
      break;
    case CurveType::CATMULL_ROM:
      for (int i = 0; i < (int)points.size(); i++) {
        points[i].handle_type = HandleType::SMOOTH_MIRRORED;
        const double percent = get_point_percent(i);
        math::vec3 tangent(0.0f, 0.0f, 1.0f);
        evaluate_tangent(percent, tangent);
        if (knot_parametrization > 0.0f) {
          compute_cat_points(i);
          points[i].set_tangent2_position(
            points[i].position +
            tangent.normal() * (m_cat_p[0] - m_cat_p[2]).length() / 6.0f);
        } else {
          points[i].set_tangent2_position(points[i].position + tangent / 3.0f);
        }
      }
      break;
    case CurveType::B_SPLINE:
      break;
    default:
      break;
  }
  type = CurveType::BEZIER;
}

void
spline_curve::format_from_to(double& from, double& to, bool prevent_invert)
{
  from = dmath::clamp01(from);
  to = dmath::clamp01(to);
  if (prevent_invert && from > to) {
    const double tmp = from;
    from = to;
    to = tmp;
  } else {
    to = dmath::clamp(to, 0.0, 1.0);
  }
}

double
spline_curve::get_closest_point(int iterations_count,
                                const math::vec3& point,
                                double start,
                                double end,
                                int slices) const
{
  if (iterations_count <= 0) {
    const float start_dist = (point - evaluate_position(start)).length2();
    const float end_dist = (point - evaluate_position(end)).length2();
    if (start_dist < end_dist) {
      return start;
    }
    if (end_dist < start_dist) {
      return end;
    }
    return (start + end) / 2.0;
  }
  double closest_percent = 0.0;
  float closest_distance = 1e30f;
  const double tick = (end - start) / slices;
  double t = start;
  math::vec3 pos;
  while (true) {
    evaluate_position(t, pos);
    const float dist = (point - pos).length2();
    if (dist < closest_distance) {
      closest_distance = dist;
      closest_percent = t;
    }
    if (t == end) {
      break;
    }
    t = dmath::move(t, end, tick);
  }
  double new_start = closest_percent - tick;
  if (new_start < start) {
    new_start = start;
  }
  double new_end = closest_percent + tick;
  if (new_end > end) {
    new_end = end;
  }
  return get_closest_point(iterations_count - 1, point, new_start, new_end, slices);
}

void
spline_curve::calculate_position(math::vec3& position,
                                 double percent,
                                 int point_index) const
{
  switch (type) {
    case CurveType::CATMULL_ROM:
      compute_cat_points(point_index);
      if (knot_parametrization < 0.000001f) {
        calculate_catmull_rom_position_fast(position, percent);
      } else {
        calculate_catmull_rom_components(percent);
        calculate_catmull_rom_position(percent, position);
      }
      break;
    case CurveType::BEZIER:
      calculate_bezier_position(position, percent, point_index);
      break;
    case CurveType::B_SPLINE:
      compute_cat_points(point_index);
      calculate_b_spline_position(position, percent);
      break;
    case CurveType::LINEAR:
      compute_cat_points(point_index);
      calculate_linear_position(position, percent);
      break;
  }
}

void
spline_curve::calculate_tangent(math::vec3& tangent,
                                double percent,
                                int point_index) const
{
  switch (type) {
    case CurveType::CATMULL_ROM:
      compute_cat_points(point_index);
      if (knot_parametrization < 0.000001f) {
        calculate_catmull_rom_tangent_fast(tangent, percent);
      } else {
        calculate_catmull_rom_components(percent);
        calculate_catmull_rom_tangent(percent, tangent);
      }
      break;
    case CurveType::BEZIER:
      calculate_bezier_tangent(tangent, percent, point_index);
      break;
    case CurveType::LINEAR:
      compute_cat_points(point_index);
      calculate_linear_tangent(tangent, percent);
      break;
    default:
      break;
  }
}

void
spline_curve::calculate_position_and_tangent(double percent,
                                             int point_index,
                                             math::vec3& position,
                                             math::vec3& tangent) const
{
  switch (type) {
    case CurveType::CATMULL_ROM:
      compute_cat_points(point_index);
      if (knot_parametrization < 0.000001f) {
        calculate_catmull_rom_position_fast(position, percent);
        calculate_catmull_rom_tangent_fast(tangent, percent);
      } else {
        calculate_catmull_rom_components(percent);
        calculate_catmull_rom_position(percent, position);
        calculate_catmull_rom_tangent(percent, tangent);
      }
      break;
    case CurveType::BEZIER:
      calculate_bezier_position(position, percent, point_index);
      calculate_bezier_tangent(tangent, percent, point_index);
      break;
    case CurveType::B_SPLINE:
      compute_cat_points(point_index);
      calculate_b_spline_position(position, percent);
      break;
    case CurveType::LINEAR:
      compute_cat_points(point_index);
      calculate_linear_position(position, percent);
      calculate_linear_tangent(tangent, percent);
      break;
  }
}

void
spline_curve::calculate_linear_position(math::vec3& position, double t) const
{
  position = m_cat_p[1].lerp(m_cat_p[2], (float)t);
}

void
spline_curve::calculate_linear_tangent(math::vec3& tangent, double t) const
{
  (void)t;
  if (linear_average_direction) {
    tangent = dmath::slerp_vec3(m_cat_p[1] - m_cat_p[0], m_cat_p[2] - m_cat_p[1], 0.5f);
  } else {
    tangent = m_cat_p[2] - m_cat_p[1];
  }
}

void
spline_curve::calculate_b_spline_position(math::vec3& position, double time) const
{
  if (points.size() > 0) {
    position = points[0].position;
  }
  if (points.size() > 1) {
    const float tf = (float)dmath::clamp01(time);
    position = ((-m_cat_p[0] + m_cat_p[2]) * 0.5f +
                ((m_cat_p[0] - m_cat_p[1] * 2.0f + m_cat_p[2]) * 0.5f +
                 (-m_cat_p[0] + m_cat_p[1] * 3.0f - m_cat_p[2] * 3.0f + m_cat_p[3]) *
                   (tf / 6.0f)) *
                    tf) *
                   tf +
                 (m_cat_p[0] + m_cat_p[1] * 4.0f + m_cat_p[2]) / 6.0f;
  }
}

void
spline_curve::calculate_bezier_position(math::vec3& position, double t, int i) const
{
  if (points.size() > 0) {
    position = points[0].position;
  } else {
    return;
  }
  if (!closed && points.size() == 1) {
    return;
  }
  t = dmath::clamp01(t);
  int it = i + 1;
  if (it >= (int)points.size()) {
    it = 0;
  }
  const float ft = (float)t;
  const float nt = 1.0f - ft;
  position = points[i].position * (nt * nt * nt) +
             points[i].tangent2 * (3.0f * nt * nt * ft) +
             points[it].tangent * (3.0f * nt * ft * ft) +
             points[it].position * (ft * ft * ft);
}

void
spline_curve::calculate_bezier_tangent(math::vec3& tangent, double t, int i) const
{
  if (points.size() > 0) {
    tangent = points[0].tangent;
  } else {
    return;
  }
  if (!closed && points.size() == 1) {
    return;
  }
  t = dmath::clamp01(t);
  int it = i + 1;
  if (it >= (int)points.size()) {
    it = 0;
  }
  const float ft = (float)t;
  const float nt = 1.0f - ft;
  tangent = points[i].position * (-3.0f * nt * nt) +
            points[i].tangent2 * (3.0f * nt * nt - 6.0f * ft * nt) +
            points[it].tangent * (-3.0f * ft * ft + 6.0f * ft * nt) +
            points[it].position * (3.0f * ft * ft);
}

void
spline_curve::calculate_catmull_rom_components(double t) const
{
  const float t0 = 0.0f;
  m_t1 = get_interval(m_cat_p[0], m_cat_p[1]);
  m_t2 = get_interval(m_cat_p[1], m_cat_p[2]) + m_t1;
  m_t3 = get_interval(m_cat_p[2], m_cat_p[3]) + m_t2;
  const float tf = m_t1 + (m_t2 - m_t1) * (float)t;

  m_a1 = m_cat_p[0] * ((m_t1 - tf) / (m_t1 - t0)) + m_cat_p[1] * ((tf - t0) / (m_t1 - t0));
  m_a2 = m_cat_p[1] * ((m_t2 - tf) / (m_t2 - m_t1)) + m_cat_p[2] * ((tf - m_t1) / (m_t2 - m_t1));
  m_a3 = m_cat_p[2] * ((m_t3 - tf) / (m_t3 - m_t2)) + m_cat_p[3] * ((tf - m_t2) / (m_t3 - m_t2));

  m_b1 = m_a1 * ((m_t2 - tf) / (m_t2 - t0)) + m_a2 * ((tf - t0) / (m_t2 - t0));
  m_b2 = m_a2 * ((m_t3 - tf) / (m_t3 - m_t1)) + m_a3 * ((tf - m_t1) / (m_t3 - m_t1));
}

void
spline_curve::calculate_catmull_rom_position(double t, math::vec3& position) const
{
  const float tf = m_t1 + (m_t2 - m_t1) * (float)t;
  position = m_b1 * ((m_t2 - tf) / (m_t2 - m_t1)) + m_b2 * ((tf - m_t1) / (m_t2 - m_t1));
}

void
spline_curve::calculate_catmull_rom_tangent(double t, math::vec3& tangent) const
{
  const float tf = m_t1 + (m_t2 - m_t1) * (float)t;
  const math::vec3 a1p = (m_cat_p[1] - m_cat_p[0]) / m_t1;
  const math::vec3 a2p = (m_cat_p[2] - m_cat_p[1]) / (m_t2 - m_t1);
  const math::vec3 a3p = (m_cat_p[3] - m_cat_p[2]) / (m_t3 - m_t2);

  const math::vec3 b1p =
    (m_a2 - m_a1) / m_t2 + a1p * ((m_t2 - tf) / m_t2) + a2p * (tf / m_t2);
  const math::vec3 b2p = (m_a3 - m_a2) / (m_t3 - m_t1) +
                         a2p * ((m_t3 - tf) / (m_t3 - m_t1)) +
                         a3p * ((tf - m_t1) / (m_t3 - m_t1));

  tangent = (m_b2 - m_b1) / (m_t2 - m_t1) + b1p * ((m_t2 - tf) / (m_t2 - m_t1)) +
            b2p * ((tf - m_t1) / (m_t2 - m_t1));
}

void
spline_curve::calculate_catmull_rom_position_fast(math::vec3& position, double t) const
{
  const float t1 = (float)t;
  const float t2 = t1 * t1;
  const float t3 = t2 * t1;
  if (points.size() > 0) {
    position = points[0].position;
  }
  if (points.size() > 1) {
    position = ((m_cat_p[1] * 2.0f) + (m_cat_p[2] - m_cat_p[0]) * t1 +
                (m_cat_p[0] * 2.0f - m_cat_p[1] * 5.0f + m_cat_p[2] * 4.0f - m_cat_p[3]) *
                  t2 +
                (-m_cat_p[0] + m_cat_p[1] * 3.0f - m_cat_p[2] * 3.0f + m_cat_p[3]) * t3) *
               0.5f;
  }
}

void
spline_curve::calculate_catmull_rom_tangent_fast(math::vec3& tangent, double t) const
{
  const float t1 = (float)t;
  const float t2 = t1 * t1;
  if (points.size() > 1) {
    tangent = m_cat_p[1] * (6.0f * t2 - 6.0f * t1) +
              (m_cat_p[2] - m_cat_p[0]) * ((3.0f * t2 - 4.0f * t1 + 1.0f) * 0.5f) +
              m_cat_p[2] * (-6.0f * t2 + 6.0f * t1) +
              (m_cat_p[3] - m_cat_p[1]) * ((3.0f * t2 - 2.0f * t1) * 0.5f);
  }
}

void
spline_curve::compute_cat_points(int i) const
{
  int p1 = i - 1;
  int p2 = i;
  int p3 = i + 1;
  int p4 = i + 2;

  if (closed) {
    if (p1 < 0) {
      p1 += (int)points.size();
    }
    if (p2 >= (int)points.size()) {
      p2 -= (int)points.size();
    }
    if (p3 >= (int)points.size()) {
      p3 -= (int)points.size();
    }
    if (p4 >= (int)points.size()) {
      p4 -= (int)points.size();
    }
    m_cat_p[0] = points[p1].position;
    m_cat_p[1] = points[p2].position;
    m_cat_p[2] = points[p3].position;
    m_cat_p[3] = points[p4].position;
  } else {
    if (p1 < 0) {
      m_cat_p[0] = points[0].position;
      m_cat_p[0] += m_cat_p[0] - points[1].position;
    } else {
      m_cat_p[0] = points[p1].position;
    }

    m_cat_p[1] = points[p2].position;

    if (p3 >= (int)points.size()) {
      m_cat_p[2] = points[points.size() - 1].position;
      const math::vec3 pos = m_cat_p[2];
      m_cat_p[2] += m_cat_p[2] - points[points.size() - 2].position;
      m_cat_p[3] = m_cat_p[2] + (m_cat_p[2] - pos);
    } else {
      m_cat_p[2] = points[p3].position;
      if (p4 >= (int)points.size()) {
        m_cat_p[3] = m_cat_p[2] + (m_cat_p[2] - points[p3 - 1].position);
      } else {
        m_cat_p[3] = points[p4].position;
      }
    }
  }
}

float
spline_curve::get_interval(const math::vec3& a, const math::vec3& b) const
{
  return powf((a - b).length2(), knot_parametrization * 0.5f);
}

} // namespace spline
} // namespace geom
