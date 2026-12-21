#include "./triangle_tree.h"

#include <algorithm>
#include <vector>

#include "../math/functions.h"

namespace geom {

static const uint32 cLEAF_SIZE = 4;
// (the tree is always cut in the middle, so this is enough for 2^60 leaves)
static const int cMAX_DEPTH = 64;

struct triangle_tree::build_item
{
  geom::triangle shape;
  math::vec3 center;
  int id;
};

static inline void
grow(math::vec3& vmin, math::vec3& vmax, const math::vec3& p)
{
  vmin = math::vec3(
    math::fmin(vmin.x, p.x), math::fmin(vmin.y, p.y), math::fmin(vmin.z, p.z));
  vmax = math::vec3(
    math::fmax(vmax.x, p.x), math::fmax(vmax.y, p.y), math::fmax(vmax.z, p.z));
}

void
triangle_tree::clear()
{
  m_nodes.clear();
  m_triangles.clear();
  m_ids.clear();
}

void
triangle_tree::build(const structs::list<math::vec3>& positions,
                     const structs::list<structs::list<uint32>>& indices)
{
  clear();

  std::vector<build_item> items;
  int id = 0;
  for (_size li = 0; li < indices.size(); ++li) {
    const structs::list<uint32>& ids = indices[li];
    for (_size i = 0; i + 2 < ids.size(); i += 3, ++id) {
      if (ids[i] >= positions.size() || ids[i + 1] >= positions.size() ||
          ids[i + 2] >= positions.size()) {
        continue;
      }
      build_item item;
      item.shape = geom::triangle(
        positions[ids[i]], positions[ids[i + 1]], positions[ids[i + 2]]);
      item.center = item.shape.center();
      item.id = id;
      items.push_back(item);
    }
  }
  if (items.empty()) {
    return;
  }

  m_triangles.reserve(items.size());
  m_ids.reserve(items.size());
  m_nodes.reserve(items.size());
  build_node(&items[0], 0, (uint32)items.size());
}

void
triangle_tree::build_node(build_item* items, uint32 first, uint32 count)
{
  node made;
  made.vmin = made.vmax = items[first].shape.a;
  math::vec3 cmin = items[first].center, cmax = cmin;
  for (uint32 i = first; i < first + count; ++i) {
    grow(made.vmin, made.vmax, items[i].shape.a);
    grow(made.vmin, made.vmax, items[i].shape.b);
    grow(made.vmin, made.vmax, items[i].shape.c);
    grow(cmin, cmax, items[i].center);
  }

  made.first = m_triangles.size();
  made.count = count <= cLEAF_SIZE ? count : 0;
  const _size self = m_nodes.size();
  m_nodes.push_back(made);
  if (made.count > 0) {
    for (uint32 i = first; i < first + count; ++i) {
      m_triangles.push_back(items[i].shape);
      m_ids.push_back(items[i].id);
    }
    return;
  }

  // half of them to each side, along the longest side of the box
  const math::vec3 size = cmax - cmin;
  const int axis = size.x >= size.y ? (size.x >= size.z ? 0 : 2)
                                    : (size.y >= size.z ? 1 : 2);
  const uint32 half = count / 2;
  std::nth_element(items + first,
                   items + first + half,
                   items + first + count,
                   [axis](const build_item& l, const build_item& r) {
                     return l.center[axis] < r.center[axis];
                   });
  build_node(items, first, half);
  m_nodes[self].first = m_nodes.size();
  build_node(items, first + half, count - half);
}

// The distance at which the ray comes into the box; false: it misses it.
static inline bool
ray_meets_box(const math::vec3& origin,
              const math::vec3& inv_dir,
              const math::vec3& vmin,
              const math::vec3& vmax,
              float max_distance,
              float& enter)
{
  float from = 0.0f, to = max_distance;
  for (int i = 0; i < 3; ++i) {
    const float t0 = (vmin[i] - origin[i]) * inv_dir[i];
    const float t1 = (vmax[i] - origin[i]) * inv_dir[i];
    // (written so that a 0 * infinity does not cut anything off)
    const float lo = t0 < t1 ? t0 : t1, hi = t0 < t1 ? t1 : t0;
    from = lo > from ? lo : from;
    to = hi < to ? hi : to;
  }
  enter = from;
  return from <= to;
}

int
triangle_tree::raycast(const math::vec3& origin,
                       const math::vec3& dir,
                       float min_distance,
                       float& distance,
                       geom::triangle* hit) const
{
  if (m_nodes.size() == 0) {
    return -1;
  }
  math::vec3 inv;
  for (int i = 0; i < 3; ++i) {
    const float d = dir[i];
    inv[i] = 1.0f / (math::fabs(d) > 1e-20f ? d : (d < 0.0f ? -1e-20f : 1e-20f));
  }

  int best = -1;
  uint32 stack[cMAX_DEPTH];
  int depth = 0;
  float enter;
  if (ray_meets_box(
        origin, inv, m_nodes[0].vmin, m_nodes[0].vmax, distance, enter)) {
    stack[depth++] = 0;
  }
  while (depth > 0) {
    const uint32 at = stack[--depth];
    const node& nod = m_nodes[at];
    if (nod.count > 0) {
      for (uint32 i = nod.first; i < nod.first + nod.count; ++i) {
        float d;
        if (m_triangles[i].raycast(origin, dir, d) && d < distance &&
            d > min_distance) {
          distance = d;
          best = (int)i;
        }
      }
      continue;
    }
    float e0, e1;
    const node& c0 = m_nodes[at + 1];
    const node& c1 = m_nodes[nod.first];
    const bool m0 = ray_meets_box(origin, inv, c0.vmin, c0.vmax, distance, e0);
    const bool m1 = ray_meets_box(origin, inv, c1.vmin, c1.vmax, distance, e1);
    // the near one goes on top
    if (m0 && m1) {
      stack[depth++] = e0 < e1 ? nod.first : at + 1;
      stack[depth++] = e0 < e1 ? at + 1 : nod.first;
    } else if (m0) {
      stack[depth++] = at + 1;
    } else if (m1) {
      stack[depth++] = nod.first;
    }
  }
  if (best < 0) {
    return -1;
  }
  if (hit != NULL) {
    *hit = m_triangles[best];
  }
  return m_ids[best];
}

void
triangle_tree::find(const math::vec3& vmin,
                    const math::vec3& vmax,
                    structs::list<geom::triangle>& found,
                    structs::list<int>* found_ids) const
{
  if (m_nodes.size() == 0) {
    return;
  }
  uint32 stack[cMAX_DEPTH];
  int depth = 0;
  stack[depth++] = 0;
  while (depth > 0) {
    const uint32 at = stack[--depth];
    const node& nod = m_nodes[at];
    if (nod.vmin.x > vmax.x || nod.vmin.y > vmax.y || nod.vmin.z > vmax.z ||
        nod.vmax.x < vmin.x || nod.vmax.y < vmin.y || nod.vmax.z < vmin.z) {
      continue;
    }
    if (nod.count == 0) {
      stack[depth++] = nod.first;
      stack[depth++] = at + 1;
      continue;
    }
    for (uint32 i = nod.first; i < nod.first + nod.count; ++i) {
      const geom::triangle& tri = m_triangles[i];
      math::vec3 lo = tri.a, hi = tri.a;
      grow(lo, hi, tri.b);
      grow(lo, hi, tri.c);
      if (lo.x > vmax.x || lo.y > vmax.y || lo.z > vmax.z || hi.x < vmin.x ||
          hi.y < vmin.y || hi.z < vmin.z) {
        continue;
      }
      found.push_back(tri);
      if (found_ids != NULL) {
        found_ids->push_back(m_ids[i]);
      }
    }
  }
}

static inline float
box_distance2(const math::vec3& p, const math::vec3& vmin, const math::vec3& vmax)
{
  float sum = 0.0f;
  for (int i = 0; i < 3; ++i) {
    const float d =
      math::fmax(math::fmax(vmin[i] - p[i], p[i] - vmax[i]), 0.0f);
    sum += d * d;
  }
  return sum;
}

int
triangle_tree::closest(const math::vec3& p,
                       float distance,
                       math::vec3& point) const
{
  int best = -1;
  if (m_nodes.size() == 0) {
    return best;
  }
  float best2 = distance * distance;
  uint32 stack[cMAX_DEPTH];
  int depth = 0;
  stack[depth++] = 0;
  while (depth > 0) {
    const uint32 at = stack[--depth];
    const node& nod = m_nodes[at];
    if (box_distance2(p, nod.vmin, nod.vmax) > best2) {
      continue;
    }
    if (nod.count == 0) {
      const node& c0 = m_nodes[at + 1];
      const node& c1 = m_nodes[nod.first];
      const bool firstNear = box_distance2(p, c0.vmin, c0.vmax) <
                             box_distance2(p, c1.vmin, c1.vmax);
      stack[depth++] = firstNear ? nod.first : at + 1;
      stack[depth++] = firstNear ? at + 1 : nod.first;
      continue;
    }
    for (uint32 i = nod.first; i < nod.first + nod.count; ++i) {
      const math::vec3 on = m_triangles[i].closest_point(p);
      const float d2 = (on - p).length2();
      if (d2 <= best2) {
        best2 = d2;
        best = m_ids[i];
        point = on;
      }
    }
  }
  return best;
}

} // namespace geom
