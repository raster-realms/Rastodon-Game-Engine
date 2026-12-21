#include "./meshdata.h"

namespace scene {
namespace visual {

bool
mesh_data::find_triangle(int triangle, uint32 (&corners)[3], int& slot) const
{
  _size at = (_size)triangle * 3;
  for (slot = 0; triangle >= 0 && slot < (int)mat_indices.size(); ++slot) {
    const structs::list<uint32>& indices = mat_indices[slot];
    const _size count = indices.size() / 3 * 3;
    if (at < count) {
      for (int i = 0; i < 3; ++i) {
        corners[i] = indices[at + i];
      }
      return true;
    }
    at -= count;
  }
  return false;
}

// (along the last edge of each triangle, the uvs have no say in it)
void
mesh_data::make_tangents()
{
  tangents.resize(positions.size());
  for (_size mi = 0; mi < mat_indices.size(); ++mi) {
    const structs::list<uint32>& indices = mat_indices[mi];
    for (_size i = 0; i + 2 < indices.size(); i += 3) {
      const uint32 a = indices[i], b = indices[i + 1], c = indices[i + 2];
      const math::vec3 along = positions[c] - positions[a];
      tangents[a] = along;
      tangents[b] = along;
      tangents[c] = along - normals[c] * normals[c].dot(along);
    }
  }
}

void
mesh_data::add_quad(const math::vec3& r0,
                    const math::vec3& r1,
                    const math::vec3& r2,
                    const math::vec3& r3,
                    const math::vec2& uv0,
                    const math::vec2& uv1,
                    const math::vec2& uv2,
                    const math::vec2& uv3,
                    const math::vec3& qnormal,
                    const math::vec3& qtang,
                    const _size mati)
{
  ASSERT(uvs.size() > mati && default_mat_refs.size() > mati);

  const uint32 first = num_vertices();

  positions.push_back(r0);
  positions.push_back(r1);
  positions.push_back(r2);
  positions.push_back(r3);

  uvs[mati].push_back(uv0);
  uvs[mati].push_back(uv1);
  uvs[mati].push_back(uv2);
  uvs[mati].push_back(uv3);

  for (int i = 0; i < 4; i++) {
    normals.push_back(qnormal);
    tangents.push_back(qtang);
  }

  static const uint32 corners[6] = { 0, 1, 2, 0, 2, 3 };
  for (int i = 0; i < 6; i++) {
    mat_indices[mati].push_back(first + corners[i]);
  }
}

}
}
