#ifndef ENGINE_SCENE_VISUAL_UVSPHERE_H_
#define ENGINE_SCENE_VISUAL_UVSPHERE_H_

#include "./mesh.h"

namespace scene {
namespace visual {

class uv_sphere_mesh : public ::scene::visual::mesh
{
public:
  uv_sphere_mesh(const structs::string& sname,
                 ::scene::visual::material* smat,
                 const uint8 horsegm = 8,
                 const uint8 vertsegm = 8,
                 const float rad = 1.0f)
    : ::scene::visual::mesh(sname)
    , radius(rad)
  {
    UV[0] = horsegm;
    UV[1] = vertsegm;
    // TODO: extract for generating rotation symmetric bodies as a whole

    // set name
    // name= sname;

    // set material
    ASSERT(smat != NULL);
    meshdata.default_mat_refs.push_back(smat->get_reference());
    structs::list<uint32>* matObj =
      meshdata.mat_indices.push_back(structs::list<uint32>());
    /*
    structs::pair<data::resource_ref, structs::list<uint32> >* matObj=
      meshdata.mat_indices.push_back(structs::pair<data::resource_ref,
    structs::list<uint32> >()); matObj->first= smat->get_reference();
    matObj->second= structs::list<uint32>();
    */

    ASSERT(matObj != NULL);
    structs::list<uint32>& indices_ = *matObj;

    // add mat uvs
    structs::list<math::vec2>* matuvs_ =
      meshdata.uvs.push_back(structs::list<math::vec2>());

    // generate vertex data
    float hor_segm_angle__ = 360.0f / horsegm;
    float vert_segm_angle__ = 180.0f / vertsegm;
    float cvert_angle_ = -90.0f;

    for (int y = 0; y <= vertsegm; y++) {
      float rad_manip = rad * math::fast_cos(cvert_angle_ * cDEG2RAD);
      float chor_angle_ = 0.0f;
      float z_ = rad * math::fast_sin(cvert_angle_ * cDEG2RAD);
      float z_2 =
        rad * math::fast_sin((cvert_angle_ + vert_segm_angle__) * cDEG2RAD);
      for (int x = 0; x <= horsegm; x++) {
        float x_ = 0.0f, y_ = 0.0f;
        math::fast_sincos(chor_angle_ * cDEG2RAD, &y_, &x_);
        x_ = rad_manip * x_;
        y_ = rad_manip * y_;
        math::vec3 pnt_ = math::vec3(x_, y_, z_);

        // add vertex data
        meshdata.positions.push_back(pnt_);
        math::vec3* norm_ = meshdata.normals.push_back(pnt_.normal());
        math::vec3 bitang_ = (math::vec3(x_, y_, z_2) - pnt_).normal();
        meshdata.tangents.push_back(bitang_.cross(*norm_).normal());
        matuvs_->push_back(math::vec2((float)x_ / hor_segm_angle__,
                                      (float)y / vert_segm_angle__));

        // hor. angle actual
        chor_angle_ -= hor_segm_angle__;
      }
      // vert angle actual
      cvert_angle_ += vert_segm_angle__;
    }

    // generate triangle data
    int hor_cnt__ = horsegm + 1;
    for (int ring = 0; ring < vertsegm; ring++) {
      for (int i = 0; i < hor_cnt__ - 1; i++) {
        // index gen
        uint32 i0 = ring * hor_cnt__ + i;
        uint32 i1 = (ring + 1) * hor_cnt__ + i;
        uint32 i2 = ring * hor_cnt__ + i + 1;
        uint32 i3 = (ring + 1) * hor_cnt__ + i + 1;

        // set indices
        indices_.push_back(i0);
        indices_.push_back(i1);
        indices_.push_back(i2);
        indices_.push_back(i2);
        indices_.push_back(i1);
        indices_.push_back(i3);
      }
    }

    // set collider volume
    geom::sphere* sph_coll =
      new geom::sphere(math::vec3(0.0f, 0.0f, 0.0f), rad);
    bake_set_collider(sph_coll);
  }

  ~uv_sphere_mesh() {}

  uint8 UV[2];
  float radius;
};

}
}
#endif