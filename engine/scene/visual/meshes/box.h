#ifndef ENGINE_SCENE_VISUAL_BOX_H_
#define ENGINE_SCENE_VISUAL_BOX_H_

#include "../../../platf.h"
#include "./mesh.h"

namespace scene {
namespace visual {

class box_mesh : public ::scene::visual::mesh
{
public:
  // uvRect is (u, v, width, height) in texture space, every face of the box maps
  // onto it. The default covers the whole texture.
  box_mesh(const structs::string& bname,
           const math::vec3& bsize,
           ::scene::visual::material* bmat,
           const bool inverse = false,
           const math::vec4& uvRect = math::vec4(0.0f, 0.0f, 1.0f, 1.0f))
    : ::scene::visual::mesh(bname)
    , edge_lengths(bsize)
    , is_inverse(inverse)
  {
    // set material
    ASSERT(bmat != NULL)
    meshdata.default_mat_refs.push_back(bmat->get_reference());
    structs::list<uint32>* matObj =
      meshdata.mat_indices.push_back(structs::list<uint32>());

    // add mat uvs
    structs::list<math::vec2>* matuvs_ =
      meshdata.uvs.push_back(structs::list<math::vec2>());

    const math::vec3 width_ = cGLOBAL_VEC_SIDE * bsize.x;
    const math::vec3 depth_ = cGLOBAL_VEC_FORWARD * bsize.y;
    const math::vec3 height_ = cGLOBAL_VEC_UP * bsize.z;

    // vertices
    math::vec3 v000 = -width_ / 2.0f - depth_ / 2.0f - height_ / 2.0f;
    math::vec3 v001 = v000 + height_;
    math::vec3 v010 = v000 + width_;
    math::vec3 v011 = v000 + width_ + height_;
    math::vec3 v100 = v000 + depth_;
    math::vec3 v101 = v000 + depth_ + height_;
    math::vec3 v110 = v000 + width_ + depth_;
    math::vec3 v111 = v000 + width_ + depth_ + height_;

    // base uvs
    math::vec2 uv0 = math::vec2(uvRect.x, uvRect.y);
    math::vec2 uv1 = math::vec2(uvRect.x, uvRect.y + uvRect.w);
    math::vec2 uv2 = math::vec2(uvRect.x + uvRect.z, uvRect.y + uvRect.w);
    math::vec2 uv3 = math::vec2(uvRect.x + uvRect.z, uvRect.y);

    if (inverse == false) {
      meshdata.add_quad(v000,
                        v001,
                        v101,
                        v100,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        -cGLOBAL_VEC_SIDE,
                        -cGLOBAL_VEC_FORWARD,
                        0); //-x
      meshdata.add_quad(v110,
                        v111,
                        v011,
                        v010,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        cGLOBAL_VEC_SIDE,
                        cGLOBAL_VEC_FORWARD,
                        0); //+x
      meshdata.add_quad(v000,
                        v100,
                        v110,
                        v010,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        -cGLOBAL_VEC_UP,
                        cGLOBAL_VEC_FORWARD,
                        0); //-z
      meshdata.add_quad(v101,
                        v001,
                        v011,
                        v111,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        cGLOBAL_VEC_UP,
                        cGLOBAL_VEC_FORWARD,
                        0); //+z
      meshdata.add_quad(v010,
                        v011,
                        v001,
                        v000,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        -cGLOBAL_VEC_FORWARD,
                        cGLOBAL_VEC_SIDE,
                        0); //-y
      meshdata.add_quad(v100,
                        v101,
                        v111,
                        v110,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        cGLOBAL_VEC_FORWARD,
                        -cGLOBAL_VEC_SIDE,
                        0); //+y
    } else {
      meshdata.add_quad(v100,
                        v101,
                        v001,
                        v000,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        -cGLOBAL_VEC_SIDE,
                        -cGLOBAL_VEC_FORWARD,
                        0); //-x
      meshdata.add_quad(v010,
                        v011,
                        v111,
                        v110,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        cGLOBAL_VEC_SIDE,
                        cGLOBAL_VEC_FORWARD,
                        0); //+x
      meshdata.add_quad(v010,
                        v110,
                        v100,
                        v000,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        -cGLOBAL_VEC_UP,
                        cGLOBAL_VEC_FORWARD,
                        0); //-z
      meshdata.add_quad(v111,
                        v011,
                        v001,
                        v101,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        cGLOBAL_VEC_UP,
                        cGLOBAL_VEC_FORWARD,
                        0); //+z
      meshdata.add_quad(v000,
                        v001,
                        v011,
                        v010,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        -cGLOBAL_VEC_FORWARD,
                        cGLOBAL_VEC_SIDE,
                        0); //-y
      meshdata.add_quad(v110,
                        v111,
                        v101,
                        v100,
                        uv0,
                        uv1,
                        uv2,
                        uv3,
                        cGLOBAL_VEC_FORWARD,
                        -cGLOBAL_VEC_SIDE,
                        0); //+y
    }

    // set collider volume
    geom::obb* box_coll = new geom::obb(v000, v111);
    bake_set_collider(box_coll);
  }

  virtual ~box_mesh() {}

  math::vec3 edge_lengths;
  bool is_inverse;
};

}
}

#endif