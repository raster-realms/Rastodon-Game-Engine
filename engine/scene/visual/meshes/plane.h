#ifndef ENGINE_SCENE_VISUAL_PLANE_H_
#define ENGINE_SCENE_VISUAL_PLANE_H_

#include "../../../ext.h"
#include "../../../geom.h"
#include "../../../math.h"
#include "../../../platf.h"
#include "./mesh.h"


namespace scene {
namespace visual {

class plane_mesh : public ::scene::visual::mesh {
 public:
  plane_mesh(const structs::string& pname,
             float edgelen
             /* add offset and orientation */
             ,
             visual::material* material)
      : ::scene::visual::mesh(pname), edge_length(edgelen) {
    // set name
    // name= pname;

    // set material
    ASSERT(material != NULL);
    meshdata.default_mat_refs.push_back(material->get_reference());
    structs::list<uint32>* matObj =
        meshdata.mat_indices.push_back(structs::list<uint32>());
    // structs::pair<data::resource_ref, structs::list<uint32> >* matObj=
    // meshdata.mat_indices.push_back(structs::pair<data::resource_ref,
    // structs::list<uint32> >()); matObj->first= material->get_reference();
    // matObj->second= structs::list<uint32>();//indices, 6

    // add mat uvs
    structs::list<math::vec2>* matuvs_ =
        meshdata.uvs.push_back(structs::list<math::vec2>());

    math::vec3 posit[] = {
        math::vec3(-1, -1, 0) * edgelen, math::vec3(1, -1, 0) * edgelen,
        math::vec3(1, 1, 0) * edgelen, math::vec3(-1, 1, 0) * edgelen};
    math::vec2 uvs[] = {math::vec2(0.0f, 0.0f), math::vec2(1.0f, 0.0f),
                        math::vec2(1.0f, 1.0f), math::vec2(0.0f, 1.0f)};

    meshdata.add_quad(posit[0], posit[1], posit[2], posit[3], uvs[0], uvs[1],
                      uvs[2], uvs[3], cGLOBAL_VEC_UP, cGLOBAL_VEC_SIDE, 0);

    // set collider volume
    geom::obb* plane4e =
        new geom::obb(meshdata.positions[0] - cGLOBAL_VEC_UP * 1e-3,
                      meshdata.positions[2] +
                          cGLOBAL_VEC_UP * 1e-3);  // plane(cGLOBAL_VEC_UP);
    // plane4e->m_ovmin= meshData.positions[0].xy();
    // plane4e->m_ovmax= meshData.positions[2].xy();
    bake_set_collider(plane4e);
  }

  virtual ~plane_mesh() {}

  float edge_length;
};

}  // namespace visual
}  // namespace scene
#endif