#include "./spline_computer.h"

#include "./spline_math.h"

namespace geom {
namespace spline {

spline_computer::spline_computer()
  : space(SplineSpace::LOCAL)
  , evaluate_mode(EvaluateMode::CACHED)
  , sample_mode(SampleMode::DEFAULT)
  , optimize_angle_threshold(0.5f)
  , is_dirty(true)
{
  m_world.identity();
  m_world_inv.identity();
}

void
spline_computer::set_transform(const math::basis& world_basis)
{
  m_world = world_basis;
  m_world_inv = world_basis.inverse();
  is_dirty = true;
}

void
spline_computer::set_points(const structs::list<spline_point>& pts, bool rebuild_now)
{
  curve.points.clear();
  for (int i = 0; i < pts.size(); i++) {
    if (space == SplineSpace::WORLD) {
      curve.points.push_back(transform_point_to_local(pts[i]));
    } else {
      curve.points.push_back(pts[i]);
    }
  }
  is_dirty = true;
  if (rebuild_now) {
    rebuild(true);
  }
}

void
spline_computer::get_points(structs::list<spline_point>& out_points) const
{
  out_points.clear();
  for (int i = 0; i < curve.points.size(); i++) {
    if (space == SplineSpace::WORLD) {
      out_points.push_back(transform_point_to_world(curve.points[i]));
    } else {
      out_points.push_back(curve.points[i]);
    }
  }
}

void
spline_computer::get_world_points(structs::list<spline_point>& out_points) const
{
  out_points.clear();
  for (int i = 0; i < curve.points.size(); i++) {
    out_points.push_back(transform_point_to_world(curve.points[i]));
  }
}

void
spline_computer::set_world_point(int index,
                                 const spline_point& point,
                                 bool rebuild_now)
{
  if (index < 0 || index >= curve.points.size()) {
    return;
  }
  curve.points[index] = transform_point_to_local(point);
  is_dirty = true;
  if (rebuild_now) {
    rebuild(true);
  }
}

void
spline_computer::set_point(int index, const spline_point& point, bool rebuild_now)
{
  if (index < 0 || index >= curve.points.size()) {
    return;
  }
  if (space == SplineSpace::WORLD) {
    curve.points[index] = transform_point_to_local(point);
  } else {
    curve.points[index] = point;
  }
  is_dirty = true;
  if (rebuild_now) {
    rebuild(true);
  }
}

void
spline_computer::insert_point(int index, const spline_point& point, bool rebuild_now)
{
  if (index < 0) {
    index = 0;
  }
  if (index > curve.points.size()) {
    index = curve.points.size();
  }
  spline_point local_pt = point;
  if (space == SplineSpace::WORLD) {
    local_pt = transform_point_to_local(point);
  }
  curve.points.resize(curve.points.size() + 1);
  for (int i = curve.points.size() - 1; i > index; i--) {
    curve.points[i] = curve.points[i - 1];
  }
  curve.points[index] = local_pt;
  is_dirty = true;
  if (rebuild_now) {
    rebuild(true);
  }
}

void
spline_computer::remove_point(int index, bool rebuild_now)
{
  if (index < 0 || index >= curve.points.size()) {
    return;
  }
  curve.points.removeAt(index);
  is_dirty = true;
  if (rebuild_now) {
    rebuild(true);
  }
}

void
spline_computer::rebuild(bool force)
{
  if (!force && !is_dirty) {
    return;
  }
  calculate_samples();
  transform_samples();
  m_sample_collection.sample_mode = sample_mode;
  is_dirty = false;
}

spline_sample
spline_computer::evaluate(double percent) const
{
  spline_sample result;
  if (evaluate_mode == EvaluateMode::CACHED && m_sample_collection.has_samples()) {
    m_sample_collection.evaluate(percent, result);
    return result;
  }
  result = curve.evaluate(percent);
  result.position = to_world(result.position);
  result.forward = (m_world.rot() * result.forward).normal();
  result.up = (m_world.rot() * result.up).normal();
  return result;
}

math::vec3
spline_computer::evaluate_position(double percent) const
{
  if (evaluate_mode == EvaluateMode::CACHED && m_sample_collection.has_samples()) {
    return m_sample_collection.evaluate_position(percent);
  }
  return to_world(curve.evaluate_position(percent));
}

double
spline_computer::project(const math::vec3& world_point,
                          int subdivisions,
                          double from,
                          double to) const
{
  if (evaluate_mode == EvaluateMode::CACHED && m_sample_collection.has_samples()) {
    return m_sample_collection.project(world_point, subdivisions, from, to);
  }
  return curve.project(to_local(world_point), subdivisions, from, to);
}

float
spline_computer::calculate_length(double from, double to) const
{
  if (evaluate_mode == EvaluateMode::CACHED && m_sample_collection.has_samples()) {
    return m_sample_collection.calculate_length(from, to);
  }
  return curve.calculate_length(from, to);
}

double
spline_computer::travel(double start, float distance, Direction direction) const
{
  if (evaluate_mode == EvaluateMode::CACHED && m_sample_collection.has_samples()) {
    float moved = 0.0f;
    return m_sample_collection.travel(start, distance, moved, direction);
  }
  return curve.travel(start, distance, direction);
}

const sample_collection&
spline_computer::samples() const
{
  return m_sample_collection;
}

math::vec3
spline_computer::to_world(const math::vec3& local) const
{
  return local * m_world;
}

math::vec3
spline_computer::to_local(const math::vec3& world) const
{
  return world / m_world;
}

spline_point
spline_computer::transform_point_to_world(const spline_point& local) const
{
  spline_point world_pt = local;
  world_pt.position = to_world(local.position);
  world_pt.tangent = to_world(local.tangent);
  world_pt.tangent2 = to_world(local.tangent2);
  world_pt.normal = (m_world.rot() * local.normal).normal();
  return world_pt;
}

spline_point
spline_computer::transform_point_to_local(const spline_point& world) const
{
  spline_point local_pt = world;
  local_pt.position = to_local(world.position);
  local_pt.tangent = to_local(world.tangent);
  local_pt.tangent2 = to_local(world.tangent2);
  local_pt.normal = (m_world_inv.rot() * world.normal).normal();
  return local_pt;
}

void
spline_computer::calculate_samples()
{
  const int count = curve.iterations();
  m_raw_samples.clear();
  if (count <= 0) {
    m_sample_collection.samples.clear();
    return;
  }
  m_raw_samples.resize(count);
  if (sample_mode == SampleMode::UNIFORM && count > 1) {
    const float length_step = curve.calculate_length() / (count - 1);
    m_raw_samples[0] = curve.evaluate(0.0);
    double last_percent = 0.0;
    for (int i = 1; i < count - 1; i++) {
      m_raw_samples[i] = curve.evaluate(curve.travel(last_percent, length_step));
      last_percent = m_raw_samples[i].percent;
    }
    m_raw_samples[count - 1] = curve.evaluate(1.0);
  } else {
    const double step = curve.move_step();
    double percent = 0.0;
    for (int i = 0; i < count; i++) {
      m_raw_samples[i] = curve.evaluate(percent);
      percent = dmath::move(percent, 1.0, step);
    }
  }
}

void
spline_computer::transform_samples()
{
  m_sample_collection.samples.clear();
  m_sample_collection.samples.resize(m_raw_samples.size());
  for (int i = 0; i < m_raw_samples.size(); i++) {
    m_sample_collection.samples[i] = m_raw_samples[i];
    m_sample_collection.samples[i].position =
      to_world(m_raw_samples[i].position);
    m_sample_collection.samples[i].forward =
      (m_world.rot() * m_raw_samples[i].forward).normal();
    m_sample_collection.samples[i].up =
      (m_world.rot() * m_raw_samples[i].up).normal();
  }
  if (sample_mode == SampleMode::OPTIMIZED) {
    build_optimized_indices();
  } else {
    m_sample_collection.optimized_indices.clear();
  }
}

void
spline_computer::build_optimized_indices()
{
  m_sample_collection.optimized_indices.clear();
  if (m_sample_collection.samples.size() == 0) {
    return;
  }
  m_sample_collection.optimized_indices.push_back(0);
  for (int i = 1; i < m_sample_collection.samples.size() - 1; i++) {
    const math::vec3 prev =
      (m_sample_collection.samples[i].position -
       m_sample_collection.samples[i - 1].position)
        .normal();
    const math::vec3 next =
      (m_sample_collection.samples[i + 1].position -
       m_sample_collection.samples[i].position)
        .normal();
    const float angle = acosf(math::fmax(-1.0f, math::fmin(1.0f, prev.dot(next))));
    if (angle >= optimize_angle_threshold) {
      m_sample_collection.optimized_indices.push_back(i);
    }
  }
  m_sample_collection.optimized_indices.push_back(
    m_sample_collection.samples.size() - 1);
}

} // namespace spline
} // namespace geom
