#ifndef ENGINE_GEOM_MESH_COLLIDER_H_
#define ENGINE_GEOM_MESH_COLLIDER_H_

#include <atomic>

#include "../../triangle_tree.h"
#include "./collider.h"
#include "./triangle_collider.h"

namespace geom {

// The triangles of a mesh as a collider. The tree of them is made when
// something touches the mesh's box for the first time, so a mesh that nobody
// collides with costs nothing.
class mesh_collider : public geom::convex_tree_collider
{
public:
  // They belong to the mesh, and have to live as long as this.
  mesh_collider(const structs::list<math::vec3>* positions,
                const structs::list<structs::list<uint32>>* indices);
  mesh_collider(const mesh_collider& oth);

  // Call it when the mesh got other positions or indices.
  void geometry_changed();

  // in the space of the mesh
  const geom::triangle_tree& triangles() const;

  virtual geom::aabb aabound();
  virtual bool intersects(geom::collider* oth,
                          geom::collider* thiscont = NULL,
                          geom::collider* othcont = NULL);
  // "res.distance" is how far to look, "res.triangle" the place of the triangle
  // in the mesh's indices.
  virtual bool raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res);

  virtual void update(const float dt) {}
  virtual void force_update(const float dt) {}
  virtual void remove(geom::collider* coll) {}

  mCLONEABLE(geom::mesh_collider);

private:
  void find_bounds();

  const structs::list<math::vec3>* m_positions;
  const structs::list<structs::list<uint32>>* m_indices;

  mutable geom::triangle_tree m_tree;
  mutable std::atomic<bool> m_tree_ready;

  bool m_bounds_ready;
  math::vec3 m_vmin, m_vmax;

  geom::triangle_collider m_triangle; // the one that is tested
};

} // namespace geom
#endif
