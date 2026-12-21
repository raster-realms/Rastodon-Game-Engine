#include "./mesh_collider.h"

#include <mutex>

namespace geom {

mesh_collider::mesh_collider(
  const structs::list<math::vec3>* positions,
  const structs::list<structs::list<uint32>>* indices)
  : convex_tree_collider(true)
  , m_positions(positions)
  , m_indices(indices)
  , m_tree_ready(false)
  , m_bounds_ready(false)
{}

mesh_collider::mesh_collider(const mesh_collider& oth)
  : convex_tree_collider(oth)
  , m_positions(oth.m_positions)
  , m_indices(oth.m_indices)
  , m_tree_ready(false)
  , m_bounds_ready(false)
{}

void
mesh_collider::geometry_changed()
{
  m_tree_ready = false;
  m_bounds_ready = false;
  recurse_set_changed();
}

const geom::triangle_tree&
mesh_collider::triangles() const
{
  if (!m_tree_ready) {
    static std::mutex s_building;
    std::lock_guard<std::mutex> lock(s_building);
    if (!m_tree_ready) {
      m_tree.build(*m_positions, *m_indices);
      m_tree_ready = true;
    }
  }
  return m_tree;
}

void
mesh_collider::find_bounds()
{
  math::vec3 lo, hi;
  for (_size i = 0; i < m_positions->size(); ++i) {
    const math::vec3& p = (*m_positions)[i];
    for (int k = 0; k < 3; ++k) {
      lo[k] = i == 0 ? p[k] : math::fmin(lo[k], p[k]);
      hi[k] = i == 0 ? p[k] : math::fmax(hi[k], p[k]);
    }
  }
  m_vmin = lo;
  m_vmax = hi;
  m_bounds_ready = true;
}

geom::aabb
mesh_collider::aabound()
{
  if (!m_bounds_ready) {
    find_bounds();
  }
  geom::aabb box(m_vmin, m_vmax);
  box.expand(math::vec3(0.01f)); // (a flat mesh has a box too)
  box = box * basis.scale();
  box = box * basis.rot();
  box.translate(basis.pos());
  box.collider = this;
  return box;
}

bool
mesh_collider::intersects(geom::collider* oth,
                          geom::collider* thiscont,
                          geom::collider* othcont)
{
  if (!is_active || oth == NULL) {
    return false;
  }
  geom::collider* contact = thiscont != NULL ? thiscont : this;

  geom::mesh_collider* othMesh = mDYN_CAST(geom::mesh_collider*, oth);
  if (oth->type() == TYPE_PROXY ||
      (oth->type() == TYPE_CONVEXTREE && othMesh == NULL)) {
    return oth->intersects(this, othcont, contact);
  }

  // the triangles in the other one's box
  const math::basis othBasis = oth->basis;
  oth->basis = basis.inverse() * othBasis;
  const geom::aabb box = oth->aabound();
  oth->basis = othBasis;
  structs::list<geom::triangle> near_ones;
  triangles().find(box.vmin(), box.vmax(), near_ones);

  // (two big meshes into each other: too slow to be of use)
  if (othMesh != NULL && near_ones.size() >= 500) {
    return false;
  }

  bool touched = false;
  for (_size i = 0; i < near_ones.size(); ++i) {
    m_triangle.shape = near_ones[i];
    m_triangle.basis = basis;
    if (othMesh != NULL ? oth->intersects(&m_triangle, othcont, contact)
                        : m_triangle.intersects(oth, contact, othcont)) {
      touched = true;
    }
  }
  return touched;
}

bool
mesh_collider::raycast(const geom::ray& ray,
                       const geom::collider* self,
                       geom::raycast_res& res)
{
  if (!is_active || self == this) {
    return false;
  }
  const geom::ray local = ray / basis;
  geom::triangle hit;
  const int id =
    triangles().raycast(local.o, local.d, cEPS_E5, res.distance, &hit);
  if (id < 0) {
    return false;
  }
  res.normal =
    geom::triangle(basis * hit.a, basis * hit.b, basis * hit.c).normal();
  res.triangle = id;
  res.coll = this;
  res.mcoll = this;
  return true;
}

} // namespace geom
