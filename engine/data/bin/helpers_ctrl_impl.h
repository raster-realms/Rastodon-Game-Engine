#include <GL/glew.h>

#include "./helpers.h"

namespace data {

bool bin_read_ctrl(
    res::stream* binstream,
    structs::hashmap<structs::string, ::scene::armature_ctl*>& ctls,
    ::scene::armature_ctl*& outCtrl) {
  outCtrl = NULL;

  // read controller name
  structs::string ctrlName;
  bin_read_string(binstream, ctrlName);

  // read controller id
  structs::string ctrlId;
  bin_read_string(binstream, ctrlId);

  // read skin mesh id
  structs::string skinMeshId;
  bin_read_string(binstream, skinMeshId);

  // create controller instance
  ::scene::armature_ctl* ctrl = new ::scene::armature_ctl();
  ctls.set(ctrlId, ctrl);
  ctrl->name = ctrlName;
  ctrl->id = ctrlId;
  ctrl->skin_mesh_name = skinMeshId;

  // read controller bind shape matrix
  bin_read_number<float>(binstream, &ctrl->bind_shape_matrix.e00, 16);

  // read number of joints
  uint32 njoints = 0;
  bin_read_number<uint32>(binstream, &njoints, 1);
  ctrl->joints.reserve(njoints);

  // read joints
  for (uint32 ji = 0; ji < njoints; ji++) {
    ::scene::armature_ctl::armature_joint& jnt =
        *ctrl->joints.push_back(::scene::armature_ctl::armature_joint());

    // read joint name
    structs::string jntName;
    bin_read_string(binstream, jntName);

    // read joint node id
    structs::string jntNodeId;
    bin_read_string(binstream, jntNodeId);

    jnt.name = jntName;
    jnt.id = jntNodeId;
    jnt.index = ji;
    jnt.ctl = ctrl;

    // add joint to joints map
    ctrl->joints_map.set(jntName, ji);
    if (!jntNodeId.is_empty() && jntNodeId != jntName) {
      ctrl->joints_map.set(jntNodeId, ji);
    }

    // read joint transform
    // bin_read_number<float>(binstream, &jnt.transform.e00, 16);

    // read joint inverse transform
    bin_read_number<float>(binstream, &jnt.inv_bind_transform.e00, 16);
  }

  // read skin data
  uint32 ntotal = 0;
  uint32 stride = 0;

  bin_read_number<uint32>(binstream, &ntotal, 1);
  bin_read_number<uint32>(binstream, &stride, 1);
  uint32 nverts = ntotal / stride;

  // reserve skinanals1_level arrays size
  ctrl->skin_vertex_assoc.reserve(nverts);
  ctrl->skin_vertex_weights.reserve(nverts);

  // read assoc
  for (uint32 vi = 0; vi < nverts; vi++) {
    int va = 0, vb = 0, vc = 0;
    bin_read_number<int>(binstream, &va, 1);
    bin_read_number<int>(binstream, &vb, 1);
    bin_read_number<int>(binstream, &vc, 1);
    math::vec3 vassoc = math::vec3(va, vb, vc);
    ctrl->skin_vertex_assoc.push_back(vassoc);
  }

  // read weights
  for (uint32 vi = 0; vi < nverts; vi++) {
    math::vec3 vweight;
    bin_read_number<float>(binstream, &vweight.x, 1);
    bin_read_number<float>(binstream, &vweight.y, 1);
    bin_read_number<float>(binstream, &vweight.z, 1);
    ctrl->skin_vertex_weights.push_back(vweight);
  }
  outCtrl = ctrl;
  return true;
}

}  // namespace data