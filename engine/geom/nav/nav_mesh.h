#ifndef ENGINE_GEOM_NAV_NAV_MESH_H_
#define ENGINE_GEOM_NAV_NAV_MESH_H_

#include <vector>

#include "../../data/objects/components.h"
#include "../mesh_topology.h"
#include "../triangle_tree.h"

namespace scene {
namespace visual {
class mesh;
}
} // namespace scene

namespace geom {
namespace nav {

// Where one can walk on the mesh of its object, and the way from one place to
// another. It is made when somebody asks for the first time, and again when the
// object has another mesh, rotation or scale. All positions are in the world.
//
// One can walk from a triangle to the next only over an edge they share: a mesh
// put together from parts that only touch falls apart into islands.
class nav_mesh : public data::component
{
public:
  nav_mesh();
  nav_mesh(const nav_mesh& orig);
  virtual ~nav_mesh();

  mCLONEABLE(geom::nav::nav_mesh);

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  void set_max_slope(float degrees);
  inline float max_slope() const { return m_max_slope; }

  // How far a way stays from the edges of the nav mesh. It does not go through
  // gaps narrower than twice this.
  float radius;

  // Call it when the mesh itself was changed.
  void rebuild();

  // The closest place to walk on, no further than "distance".
  bool closest_point(const math::vec3& p, float distance, math::vec3& found);

  // The points of the way, from the place closest to "from" to the one closest
  // to "to" (both no further than "distance"). It stays on the ground. False:
  // there is no way.
  bool find_path(const math::vec3& from,
                 const math::vec3& to,
                 float distance,
                 structs::list<math::vec3>& path);

  // The edges of the walkable parts, two points for each line.
  void outline(structs::list<math::vec3>& lines);

private:
  // an edge on the way
  struct portal
  {
    math::vec3 left, right;
    int left_point, right_point;
  };
  struct corner
  {
    math::vec3 pos;
    int portal; // it is at this one
    int point;  // of the ground, -1: it is an end of the way
  };
  // a triangle on the way, and over which of its edges to leave it
  struct step
  {
    int triangle;
    int side;
  };

  bool update();
  void build(::scene::visual::mesh* mesh, const math::basis& axes);
  bool find_triangles(const math::vec3& from,
                      int first,
                      const math::vec3& to,
                      int last,
                      std::vector<step>& steps) const;
  void measure_clearance();
  bool is_closed(const mesh_topology::edge& edge) const;
  int side_of_point(int triangle, int point) const;
  portal portal_of(const step& from) const;
  void pull_straight(const math::vec3& start,
                     const math::vec3& end,
                     const std::vector<portal>& portals,
                     std::vector<corner>& corners) const;
  bool go_around_other_side(const std::vector<corner>& corners,
                            std::vector<step>& steps) const;

  float m_max_slope;

  // what it was made from
  const ::scene::visual::mesh* m_mesh;
  _size m_mesh_size;
  math::vec3 m_axes[3];
  // the object's position is not in it, so it can move freely
  math::vec3 m_position;

  mesh_topology m_ground; // only the walkable triangles
  triangle_tree m_tree;
  structs::list<uint32> m_open_side; // for every point: 1 at an edge of it
  // how far every point is from the edges, but no more than the radius
  structs::list<float> m_clearance;
  float m_clearance_radius; // it is for this one
};

} // namespace nav
} // namespace geom

#endif
