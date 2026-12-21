#include "./mesh_topology.h"

#include <string.h>
#include <unordered_map>

namespace geom {

struct point_key
{
  float x, y, z;
  bool operator==(const point_key& oth) const
  {
    return x == oth.x && y == oth.y && z == oth.z;
  }
};

struct point_hash
{
  size_t operator()(const point_key& key) const
  {
    uint32 bits[3];
    memcpy(bits, &key, sizeof(bits));
    return (size_t)(bits[0] * 73856093u ^ bits[1] * 19349663u ^
                    bits[2] * 83492791u);
  }
};

void
mesh_topology::build(const structs::list<math::vec3>& positions,
                     const structs::list<structs::list<uint32>>& indices)
{
  points.clear();
  point_of.clear();
  edges.clear();
  triangles.clear();
  ids.clear();

  std::unordered_map<point_key, uint32, point_hash> known;
  point_of.reserve(positions.size());
  for (_size i = 0; i < positions.size(); ++i) {
    // (+ 0: a -0 is the same as a 0, but has other bits)
    const point_key key = { positions[i].x + 0.0f,
                            positions[i].y + 0.0f,
                            positions[i].z + 0.0f };
    const auto added =
      known.insert(std::make_pair(key, (uint32)points.size()));
    if (added.second) {
      points.push_back(positions[i]);
    }
    point_of.push_back(added.first->second);
  }

  std::unordered_map<uint64, int> edgeOf;
  int id = 0;
  for (_size li = 0; li < indices.size(); ++li) {
    const structs::list<uint32>& list = indices[li];
    for (_size i = 0; i + 2 < list.size(); i += 3, ++id) {
      if (list[i] >= positions.size() || list[i + 1] >= positions.size() ||
          list[i + 2] >= positions.size()) {
        continue;
      }
      triangle tri;
      for (int k = 0; k < 3; ++k) {
        tri.points[k] = point_of[list[i + k]];
      }
      if (tri.points[0] == tri.points[1] || tri.points[1] == tri.points[2] ||
          tri.points[2] == tri.points[0]) {
        continue;
      }
      const int self = (int)triangles.size();
      for (int k = 0; k < 3; ++k) {
        const uint32 p0 = tri.points[k], p1 = tri.points[(k + 1) % 3];
        const uint32 lo = p0 < p1 ? p0 : p1, hi = p0 < p1 ? p1 : p0;
        const auto added = edgeOf.insert(
          std::make_pair(((uint64)hi << 32) | lo, (int)edges.size()));
        if (added.second) {
          edge made;
          made.a = p0;
          made.b = p1;
          made.triangles[0] = self;
          made.triangles[1] = -1;
          edges.push_back(made);
        } else if (edges[added.first->second].triangles[1] < 0) {
          edges[added.first->second].triangles[1] = self;
        }
        tri.edges[k] = added.first->second;
      }
      triangles.push_back(tri);
      ids.push_back(id);
    }
  }
}

int
mesh_topology::neighbour(int triangle, int side) const
{
  const edge& shared = edges[triangles[triangle].edges[side]];
  if (shared.triangles[0] == triangle) {
    return shared.triangles[1];
  }
  return shared.triangles[1] == triangle ? shared.triangles[0] : -1;
}

} // namespace geom
