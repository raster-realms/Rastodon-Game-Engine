#ifndef ENGINE_SCENE_VISUAL_MESHDATA_H_
#define ENGINE_SCENE_VISUAL_MESHDATA_H_

#include "../../../ext.h"
#include "../../../math.h"
#include "../../../platf.h"

#include "../../../data/memstore/memstore_resource.h"

#include "../core/material.h"

namespace scene {
namespace visual {

// What is drawn, and nothing else. To pick or to collide with it there is
// geom::mesh_collider, and geom::mesh_topology for which triangles share an
// edge.
class mesh_data
{
public:
  inline uint32 num_vertices() const { return positions.size(); }
  inline uint32 num_inputs() const { return input_semantics.size(); }

  structs::list<math::vec3> positions;
  structs::list<math::vec3> normals;
  structs::list<math::vec3> tangents;

  // materials index table
  ::scene::visual::material_refs_list
    default_mat_refs; // References to default drawable materials

  structs::list<structs::list<uint32>>
    mat_indices; // vertex indices, that belong to a particular material

  structs::list<structs::list<math::vec2>> uvs;
  structs::list<structs::list<math::vec4>> colors;

  structs::list<uint32> input_semantics;

  // The corners of a triangle (raycast_res::triangle) and the material slot
  // it is in. False: there is no such triangle.
  bool find_triangle(int triangle, uint32 (&corners)[3], int& slot) const;

  void make_tangents();

  void add_quad(const math::vec3& r0,
                const math::vec3& r1,
                const math::vec3& r2,
                const math::vec3& r3,
                const math::vec2& uv0,
                const math::vec2& uv1,
                const math::vec2& uv2,
                const math::vec2& uv3,
                const math::vec3& qnormal,
                const math::vec3& qtang,
                const _size mati);
};

}
}
#endif
