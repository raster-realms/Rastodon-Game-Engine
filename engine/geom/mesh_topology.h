#ifndef ENGINE_GEOM_MESH_TOPOLOGY_H_
#define ENGINE_GEOM_MESH_TOPOLOGY_H_

#include "../math.h"
#include "../platf.h"

namespace geom {

// Which triangles of a mesh share an edge. A mesh does not have this, it is
// made from its positions and indices by whoever needs it.
class mesh_topology
{
public:
  struct edge
  {
    uint32 a, b;      // points
    int triangles[2]; // -1: none (a third one at the same edge is left out)
  };

  struct triangle
  {
    uint32 points[3];
    int edges[3]; // from point i to the next one
  };

  // Vertices at the same position are one point. "indices" as in
  // triangle_tree::build; triangles without three different points are skipped,
  // so "ids" has the place of each triangle in the indices.
  void build(const structs::list<math::vec3>& positions,
             const structs::list<structs::list<uint32>>& indices);

  // The triangle on the other side of one of its edges, -1 if there is none.
  int neighbour(int triangle, int side) const;

  structs::list<math::vec3> points;
  structs::list<uint32> point_of; // for every vertex of the mesh
  structs::list<edge> edges;
  structs::list<triangle> triangles;
  structs::list<int> ids;
};

} // namespace geom
#endif
