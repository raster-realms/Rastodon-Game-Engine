#ifndef ENGINE_GEOM_TRIANGLE_TREE_H_
#define ENGINE_GEOM_TRIANGLE_TREE_H_

#include "../math.h"
#include "../platf.h"
#include "./prim/triangle.h"

namespace geom {

// Finds the triangles of a mesh in a box or along a ray. It has its own copy of
// them, and does not change after build().
class triangle_tree
{
public:
  // "indices": some lists of three indices per triangle. A triangle is known by
  // its place in all of them, one list after the other.
  void build(const structs::list<math::vec3>& positions,
             const structs::list<structs::list<uint32>>& indices);
  void clear();

  inline _size size() const { return m_triangles.size(); }

  // The nearest triangle between "min_distance" and "distance", which becomes
  // the distance to it. -1: none. "dir" may have any length.
  int raycast(const math::vec3& origin,
              const math::vec3& dir,
              float min_distance,
              float& distance,
              geom::triangle* hit = NULL) const;

  // Adds the triangles whose boxes touch this one.
  void find(const math::vec3& vmin,
            const math::vec3& vmax,
            structs::list<geom::triangle>& found,
            structs::list<int>* found_ids = NULL) const;

  // The triangle with the point closest to "p", no further than "distance".
  // -1: none.
  int closest(const math::vec3& p, float distance, math::vec3& point) const;

private:
  struct node
  {
    math::vec3 vmin, vmax;
    uint32 first; // the first triangle of a leaf, or the second child
    uint32 count; // triangles; 0: not a leaf, the first child comes next
  };
  struct build_item;

  void build_node(build_item* items, uint32 first, uint32 count);

  structs::list<node> m_nodes;
  structs::list<geom::triangle> m_triangles;
  structs::list<int> m_ids;
};

} // namespace geom
#endif
