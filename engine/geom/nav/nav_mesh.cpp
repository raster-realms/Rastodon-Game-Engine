#include "./nav_mesh.h"

#include <algorithm>
#include <float.h>
#include <functional>
#include <queue>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../../data/objects/object.h"
#include "../../math/functions.h"
#include "../../scene/visual/meshes/mesh.h"
#include "../../scene/visual/meshes/meshinstance.h"
#include "../transform.h"

namespace geom {
namespace nav {

nav_mesh::nav_mesh()
  : data::component((uint32)data::component_type::COMP_NAV_MESH)
  , radius(0.0f)
  , m_max_slope(30.0f)
  , m_mesh(NULL)
  , m_mesh_size(0)
  , m_clearance_radius(-1.0f)
{}

nav_mesh::nav_mesh(const nav_mesh& orig)
  : data::component(orig)
  , radius(orig.radius)
  , m_max_slope(orig.m_max_slope)
  , m_mesh(NULL)
  , m_mesh_size(0)
  , m_clearance_radius(-1.0f)
{
  ctx = NULL;
}

nav_mesh::~nav_mesh() {}

void
nav_mesh::to_json(data::json::object* changes_obj)
{
  (*changes_obj)["max_slope"] = m_max_slope;
  (*changes_obj)["radius"] = radius;
}

void
nav_mesh::from_json(data::json::object* changes_obj)
{
  data::json::value& slope = (*changes_obj)["max_slope"];
  if (slope.type() == data::json::value::TYPE_NUMBER) {
    set_max_slope((float)slope.unwrap<data::json::number>());
  }
  data::json::value& rad = (*changes_obj)["radius"];
  if (rad.type() == data::json::value::TYPE_NUMBER) {
    radius = (float)rad.unwrap<data::json::number>();
  }
}

void
nav_mesh::set_max_slope(float degrees)
{
  m_max_slope = math::fmax(0.0f, math::fmin(degrees, 89.0f));
  rebuild();
}

void
nav_mesh::rebuild()
{
  m_mesh = NULL;
}

// Makes it if it has to. False: the object has no mesh.
bool
nav_mesh::update()
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return false;
  }
  ::scene::visual::mesh_instance* minst =
    mDYN_CAST(::scene::visual::mesh_instance*, ctx->drawable_inst().ref());
  ::scene::visual::mesh* mesh = minst != NULL ? minst->get_mesh() : NULL;
  if (mesh == NULL || mesh->meshdata.positions.size() == 0) {
    return false;
  }

  const math::basis& world = ctx->transform()->refresh_world();
  m_position = world.pos();
  const math::vec3 axes[3] = { world * math::vec3(1.0f, 0.0f, 0.0f) - m_position,
                               world * math::vec3(0.0f, 1.0f, 0.0f) - m_position,
                               world *
                                   math::vec3(0.0f, 0.0f, 1.0f) -
                                 m_position };
  bool same = m_mesh == mesh && m_mesh_size == mesh->meshdata.positions.size();
  for (int i = 0; i < 3; ++i) {
    // (the difference also has the rounding of a far away position)
    same = same && (axes[i] - m_axes[i]).length2() < 1e-5f;
  }
  if (!same) {
    for (int i = 0; i < 3; ++i) {
      m_axes[i] = axes[i];
    }
    build(mesh, world);
  }
  return m_ground.triangles.size() > 0;
}

void
nav_mesh::build(::scene::visual::mesh* mesh, const math::basis& world)
{
  m_mesh = mesh;
  m_mesh_size = mesh->meshdata.positions.size();

  structs::list<math::vec3> positions;
  positions.reserve(m_mesh_size);
  for (_size i = 0; i < m_mesh_size; ++i) {
    positions.push_back(world * mesh->meshdata.positions[i] - m_position);
  }

  const float minUp = cosf(m_max_slope * cDEG2RAD);
  structs::list<structs::list<uint32>> indices;
  indices.push_back(structs::list<uint32>());
  for (_size mi = 0; mi < mesh->meshdata.mat_indices.size(); ++mi) {
    const structs::list<uint32>& from = mesh->meshdata.mat_indices[mi];
    for (_size i = 0; i + 2 < from.size(); i += 3) {
      if (from[i] >= m_mesh_size || from[i + 1] >= m_mesh_size ||
          from[i + 2] >= m_mesh_size) {
        continue;
      }
      const math::vec3 cross = geom::triangle(positions[from[i]],
                                              positions[from[i + 1]],
                                              positions[from[i + 2]])
                                 .cross();
      const float length = cross.length();
      if (length > 0.0f && cross.z >= minUp * length) {
        for (int k = 0; k < 3; ++k) {
          indices[0].push_back(from[i + k]);
        }
      }
    }
  }
  m_ground.build(positions, indices);

  // the tree gets the same triangles in the same order
  indices[0].clear();
  for (_size i = 0; i < m_ground.triangles.size(); ++i) {
    for (int k = 0; k < 3; ++k) {
      indices[0].push_back(m_ground.triangles[i].points[k]);
    }
  }
  m_tree.build(m_ground.points, indices);

  m_open_side.clear();
  m_open_side.resize(m_ground.points.size(), 0);
  for (_size i = 0; i < m_ground.edges.size(); ++i) {
    if (m_ground.edges[i].triangles[1] < 0) {
      m_open_side[m_ground.edges[i].a] = 1;
      m_open_side[m_ground.edges[i].b] = 1;
    }
  }
  m_clearance_radius = -1.0f;
}

void
nav_mesh::measure_clearance()
{
  if (m_clearance_radius == radius) {
    return;
  }
  m_clearance_radius = radius;
  m_clearance.clear();
  if (radius <= 0.0f) {
    return;
  }
  // the edges as triangles with no width
  structs::list<structs::list<uint32>> border;
  border.push_back(structs::list<uint32>());
  for (_size i = 0; i < m_ground.edges.size(); ++i) {
    const mesh_topology::edge& edge = m_ground.edges[i];
    if (edge.triangles[1] < 0) {
      border[0].push_back(edge.a);
      border[0].push_back(edge.b);
      border[0].push_back(edge.b);
    }
  }
  triangle_tree tree;
  tree.build(m_ground.points, border);
  m_clearance.reserve(m_ground.points.size());
  for (_size i = 0; i < m_ground.points.size(); ++i) {
    const math::vec3& p = m_ground.points[i];
    math::vec3 closest;
    m_clearance.push_back(
      tree.closest(p, radius, closest) >= 0 ? (closest - p).length() : radius);
  }
}

bool
nav_mesh::closest_point(const math::vec3& p, float distance, math::vec3& found)
{
  if (!update() || m_tree.closest(p - m_position, distance, found) < 0) {
    return false;
  }
  found = found + m_position;
  return true;
}

void
nav_mesh::outline(structs::list<math::vec3>& lines)
{
  if (!update()) {
    return;
  }
  for (_size i = 0; i < m_ground.edges.size(); ++i) {
    if (m_ground.edges[i].triangles[1] < 0) {
      lines.push_back(m_ground.points[m_ground.edges[i].a] + m_position);
      lines.push_back(m_ground.points[m_ground.edges[i].b] + m_position);
    }
  }
}

// Is there no place on it that is far enough from the edges?
bool
nav_mesh::is_closed(const mesh_topology::edge& edge) const
{
  if (m_clearance.size() == 0) {
    return false;
  }
  const float length =
    (m_ground.points[edge.a] - m_ground.points[edge.b]).length();
  return (m_clearance[edge.a] + m_clearance[edge.b] + length) * 0.5f < radius;
}

// The side that begins at this point, -1 when it is not one of the triangle's.
int
nav_mesh::side_of_point(int triangle, int point) const
{
  for (int i = 0; i < 3; ++i) {
    if ((int)m_ground.triangles[triangle].points[i] == point) {
      return i;
    }
  }
  return -1;
}

// What is left of the edge for somebody going out over it.
nav_mesh::portal
nav_mesh::portal_of(const step& from) const
{
  // (seen from above the points go counterclockwise)
  const mesh_topology::triangle& tri = m_ground.triangles[from.triangle];
  const uint32 r = tri.points[from.side], l = tri.points[(from.side + 1) % 3];
  portal made;
  made.right_point = (int)r;
  made.left_point = (int)l;
  made.right = m_ground.points[r];
  made.left = m_ground.points[l];
  const math::vec3 across = made.left - made.right;
  const float length = across.length();
  if (m_clearance.size() > 0 && length > 0.0f) {
    // (the clearance grows no faster than the way along the edge)
    const float fromRight = (radius - m_clearance[r]) / length;
    const float fromLeft = (radius - m_clearance[l]) / length;
    const float both = fromRight + fromLeft;
    const float fit = both > 1.0f ? 1.0f / both : 1.0f;
    made.right = made.right + across * (fromRight * fit);
    made.left = made.left - across * (fromLeft * fit);
  }
  return made;
}

// A* from triangle to triangle. The last step has no side to leave over.
bool
nav_mesh::find_triangles(const math::vec3& from,
                         int first,
                         const math::vec3& to,
                         int last,
                         std::vector<step>& steps) const
{
  struct state
  {
    float cost;
    int came_from;
    int side; // of came_from
    bool done;
    math::vec3 at;
  };
  const state unknown = { FLT_MAX, -1, -1, false, math::vec3(0.0f) };
  std::vector<state> states(m_ground.triangles.size(), unknown);

  typedef std::pair<float, int> entry; // what it costs at least, the triangle
  std::priority_queue<entry, std::vector<entry>, std::greater<entry>> open;
  states[first].cost = 0.0f;
  states[first].at = from;
  open.push(entry(0.0f, first));
  while (!open.empty() && !states[last].done) {
    const int at = open.top().second;
    open.pop();
    if (states[at].done) {
      continue;
    }
    states[at].done = true;
    for (int side = 0; side < 3; ++side) {
      const int next = m_ground.neighbour(at, side);
      const mesh_topology::edge& edge =
        m_ground.edges[m_ground.triangles[at].edges[side]];
      if (next < 0 || states[next].done || is_closed(edge)) {
        continue;
      }
      // the point of the edge closest to where we are
      const math::vec3& a = m_ground.points[edge.a];
      const math::vec3 along = m_ground.points[edge.b] - a;
      const float t = (states[at].at - a).dot(along) / along.length2();
      const math::vec3 over =
        a + along * math::fmax(0.0f, math::fmin(t, 1.0f));
      const float cost = states[at].cost + (over - states[at].at).length();
      if (cost < states[next].cost) {
        states[next].cost = cost;
        states[next].came_from = at;
        states[next].side = side;
        states[next].at = over;
        open.push(entry(cost + (to - over).length(), next));
      }
    }
  }
  if (!states[last].done) {
    return false;
  }
  const step arrived = { last, -1 };
  steps.push_back(arrived);
  for (int at = last; at != first; at = states[at].came_from) {
    const step made = { states[at].came_from, states[at].side };
    steps.push_back(made);
  }
  std::reverse(steps.begin(), steps.end());
  return true;
}

// seen from above: > 0 when c is to the left of the line from a to b
static inline float
turn(const math::vec3& a, const math::vec3& b, const math::vec3& c)
{
  return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

static inline bool
same_point(const math::vec3& a, const math::vec3& b)
{
  return (a - b).length2() < 1e-10f;
}

static float
distance_to_line(const math::vec3& p, const math::vec3& a, const math::vec3& b)
{
  const math::vec3 along = b - a;
  const float length2 = along.length2();
  const float t = length2 > 0.0f ? (p - a).dot(along) / length2 : 0.0f;
  return (a + along * math::fmax(0.0f, math::fmin(t, 1.0f)) - p).length();
}

// The straightest line through the portals: look from the last corner through a
// gap between "left" and "right" that only gets narrower. When a portal lies
// outside of it, the next corner is the side of the gap it went past.
void
nav_mesh::pull_straight(const math::vec3& start,
                        const math::vec3& end,
                        const std::vector<portal>& portals,
                        std::vector<corner>& corners) const
{
  corners.clear();
  corner apex = { start, -1, -1 };
  corners.push_back(apex);
  corner left = { portals[0].left, 0, portals[0].left_point };
  corner right = { portals[0].right, 0, portals[0].right_point };
  for (int i = 1; i < (int)portals.size(); ++i) {
    const portal& next = portals[i];
    const corner* passed = NULL;
    if (turn(apex.pos, right.pos, next.right) >= 0.0f) {
      if (same_point(apex.pos, right.pos) ||
          turn(apex.pos, left.pos, next.right) < 0.0f) {
        const corner closer = { next.right, i, next.right_point };
        right = closer;
      } else {
        passed = &left;
      }
    }
    if (passed == NULL && turn(apex.pos, left.pos, next.left) <= 0.0f) {
      if (same_point(apex.pos, left.pos) ||
          turn(apex.pos, right.pos, next.left) > 0.0f) {
        const corner closer = { next.left, i, next.left_point };
        left = closer;
      } else {
        passed = &right;
      }
    }
    if (passed != NULL) {
      apex = *passed;
      if (!same_point(corners.back().pos, apex.pos)) {
        corners.push_back(apex);
      }
      // (again from the portal after the corner)
      left = right = apex;
      i = apex.portal;
    }
  }
  const corner finish = { end, (int)portals.size() - 1, -1 };
  corners.push_back(finish);
}

// The triangles A* found are not always those under the straightest line. Where
// the way has a corner with ground all around, it takes the triangles on the
// other side of that corner. False: there was no such corner.
bool
nav_mesh::go_around_other_side(const std::vector<corner>& corners,
                               std::vector<step>& steps) const
{
  bool changed = false;
  int before = (int)steps.size(); // the steps from here on are done
  for (int c = (int)corners.size() - 2; c > 0; --c) {
    const int point = corners[c].point;
    if (point < 0 || m_open_side[point] ||
        (m_clearance.size() > 0 && m_clearance[point] < radius) ||
        distance_to_line(
          corners[c].pos, corners[c - 1].pos, corners[c + 1].pos) < 1e-4f) {
      continue;
    }

    // the steps that touch the corner
    int from = corners[c].portal, to = from + 1;
    while (from > 0 && side_of_point(steps[from - 1].triangle, point) >= 0) {
      --from;
    }
    while (to + 1 < (int)steps.size() &&
           side_of_point(steps[to + 1].triangle, point) >= 0) {
      ++to;
    }
    if (to >= before) {
      continue;
    }

    // turn around the corner, over the edge that the way did not take
    std::vector<step> other;
    int at = steps[from].triangle;
    int edge = m_ground.triangles[at].edges[steps[from].side];
    while (at != steps[to].triangle && other.size() < 1000) {
      // (two of the edges have the corner)
      const int leaves = side_of_point(at, point);
      const int comes = (leaves + 2) % 3;
      const step made = {
        at, m_ground.triangles[at].edges[leaves] == edge ? comes : leaves
      };
      other.push_back(made);
      edge = m_ground.triangles[at].edges[made.side];
      at = m_ground.neighbour(at, made.side);
      if (at < 0) {
        break;
      }
    }
    if (at != steps[to].triangle) {
      continue;
    }
    steps.erase(steps.begin() + from, steps.begin() + to);
    steps.insert(steps.begin() + from, other.begin(), other.end());
    before = from;
    changed = true;
  }
  if (!changed) {
    return false;
  }

  // if it comes to a triangle twice, leave out what is in between
  std::unordered_map<int, size_t> last;
  for (size_t i = 0; i < steps.size(); ++i) {
    last[steps[i].triangle] = i;
  }
  std::vector<step> direct;
  for (size_t i = 0; i < steps.size(); ++i) {
    i = last[steps[i].triangle];
    direct.push_back(steps[i]);
  }
  steps.swap(direct);
  return true;
}

bool
nav_mesh::find_path(const math::vec3& from,
                    const math::vec3& to,
                    float distance,
                    structs::list<math::vec3>& path)
{
  path.clear();
  if (!update()) {
    return false;
  }
  measure_clearance();
  math::vec3 start, end;
  const int first = m_tree.closest(from - m_position, distance, start);
  const int last = m_tree.closest(to - m_position, distance, end);
  std::vector<step> steps;
  if (first < 0 || last < 0 ||
      !find_triangles(start, first, end, last, steps)) {
    return false;
  }

  std::vector<portal> portals;
  std::vector<corner> corners;
  for (int tries = 0; tries < 50; ++tries) {
    portals.clear();
    for (size_t i = 0; i + 1 < steps.size(); ++i) {
      portals.push_back(portal_of(steps[i]));
    }
    const portal goal = { end, end, -1, -1 };
    portals.push_back(goal);
    pull_straight(start, end, portals, corners);
    if (!go_around_other_side(corners, steps)) {
      break;
    }
  }

  // Between two corners the ground can go up and down: where the line crosses
  // an edge, take the height of the edge.
  std::vector<math::vec3> points;
  points.push_back(start);
  for (size_t c = 1; c < corners.size(); ++c) {
    const math::vec3& a = corners[c - 1].pos;
    const math::vec3& b = corners[c].pos;
    for (int i = corners[c - 1].portal + 1; i < corners[c].portal; ++i) {
      const math::vec3 l = portals[i].left, r = portals[i].right;
      const float toLeft = turn(a, b, l), toRight = turn(a, b, r);
      if (toLeft - toRight > 1e-9f) {
        const float t = toLeft / (toLeft - toRight);
        points.push_back(l + (r - l) * math::fmax(0.0f, math::fmin(t, 1.0f)));
      }
    }
    points.push_back(b);
  }

  // without the points that are on the line between their neighbours
  path.push_back(points[0] + m_position);
  size_t kept = 0;
  for (size_t i = 1; i + 1 < points.size(); ++i) {
    bool needed = false;
    for (size_t k = kept + 1; k <= i && !needed; ++k) {
      needed = distance_to_line(points[k], points[kept], points[i + 1]) > 0.01f;
    }
    if (needed) {
      path.push_back(points[i] + m_position);
      kept = i;
    }
  }
  path.push_back(end + m_position);
  return true;
}

} // namespace nav
} // namespace geom
