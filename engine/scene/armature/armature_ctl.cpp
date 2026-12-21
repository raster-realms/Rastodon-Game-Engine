#include "./armature_ctl.h"

#include "../../data/memstore/memstore.h"
#include "../../data/memstore/enums.h"

namespace scene {

namespace {

bool
skeleton_has_hierarchy(const armature_ctl& ctl)
{
  for (uint32 ji = 0; ji < ctl.joints.size(); ++ji) {
    if (ctl.joints[ji].child_joint_indices.size() > 0) {
      return true;
    }
  }
  return false;
}

bool
is_mixamo_child_id(const structs::string& parentId,
                   const structs::string& childId)
{
  if (childId.getLength() <= parentId.getLength()) {
    return false;
  }
  if (!childId.starts_with(parentId.cstr())) {
    return false;
  }
  const char next = childId.cstr()[parentId.getLength()];
  return next == '_' || (next >= '0' && next <= '9');
}

void
clear_skeleton_hierarchy(armature_ctl& ctl)
{
  for (uint32 ji = 0; ji < ctl.joints.size(); ++ji) {
    ctl.joints[ji].parent_joint_index = cNPOS32;
    ctl.joints[ji].child_joint_indices.clear();
  }
  ctl.root_joint_index = cNPOS32;
}

void
build_hierarchy_from_joint_ids(armature_ctl& ctl)
{
  if (ctl.joints.size() == 0) {
    return;
  }

  clear_skeleton_hierarchy(ctl);

  for (uint32 chi = 0; chi < ctl.joints.size(); ++chi) {
    const structs::string& childId = ctl.joints[chi].id;
    uint32 parentIndex = cNPOS32;
    _size parentLen = 0;
    for (uint32 pi = 0; pi < ctl.joints.size(); ++pi) {
      if (pi == chi) {
        continue;
      }
      const structs::string& parentId = ctl.joints[pi].id;
      if (!is_mixamo_child_id(parentId, childId)) {
        continue;
      }
      if (parentId.getLength() > parentLen) {
        parentLen = parentId.getLength();
        parentIndex = pi;
      }
    }
    if (parentIndex != cNPOS32) {
      ctl.joints[parentIndex].child_joint_indices.push_back(chi);
      ctl.joints[chi].parent_joint_index = parentIndex;
    }
  }

  for (uint32 ji = 0; ji < ctl.joints.size(); ++ji) {
    if (ctl.joints[ji].parent_joint_index == cNPOS32) {
      ctl.root_joint_index = ji;
      return;
    }
  }
  ctl.root_joint_index = 0;
}

structs::string
normalize_collada_id(const structs::string& id)
{
  if (id.is_empty() || !id.starts_with("#")) {
    return id;
  }
  return id.substr(1);
}

} // namespace

armature_ctl::armature_ctl()
  : joints_map(structs::hashmap<structs::string, uint32>(64))
  , root_joint_index(cNPOS32)
  , skin_mesh_ref(NULL)
{
  bind_shape_matrix.identity();
  local_transform.identity();
}

armature_ctl::~armature_ctl() {}

void
armature_ctl::reload_from(const ::scene::armature_ctl& src)
{
  name = src.name;
  id = src.id;
  skin_mesh_name = src.skin_mesh_name;
  local_transform = src.local_transform;
  bind_shape_matrix = src.bind_shape_matrix;
  joints.clear();
  joints.reserve(src.joints.size());
  for (uint32 ji = 0; ji < src.joints.size(); ++ji) {
    joints.push_back(src.joints[ji]);
    joints[ji].ctl = this;
    joints[ji].animation = NULL;
  }
  joints_map = src.joints_map;
  root_joint_index = src.root_joint_index;
  skin_vertex_assoc = src.skin_vertex_assoc;
  skin_vertex_weights = src.skin_vertex_weights;
  skin_mesh_ref = NULL;
  is_stale = false;
}

void
armature_ctl::report_usage()
{
  if (usage_store == NULL || usage_index == cNPOS ||
      usage_bin_index == cNPOS) {
    return;
  }
  usage_store->note_resource_bind(data::res_type::RESTYPE_CONTROLLERS,
                                  usage_index,
                                  usage_bin_index);
}

bool
armature_ctl::is_used() const
{
  if (usage_store == NULL || usage_index == cNPOS ||
      usage_bin_index == cNPOS) {
    return false;
  }
  return usage_store->query_resource_used(data::res_type::RESTYPE_CONTROLLERS,
                                          usage_index,
                                          usage_bin_index);
}

uint32
armature_ctl::find_joint_index_by_id(const structs::string& id) const
{
  if (id.is_empty() || joints.size() == 0) {
    return cNPOS32;
  }

  const structs::string normId = normalize_collada_id(id);
  for (uint32 ji = 0; ji < joints.size(); ji++) {
    if (joints[ji].id == normId || joints[ji].id == id) {
      return ji;
    }
  }

  const uint32* mapped = joints_map[normId.cstr()];
  if (mapped != NULL) {
    return *mapped;
  }
  mapped = joints_map[id.cstr()];
  if (mapped != NULL) {
    return *mapped;
  }

  const char* normCstr = normId.cstr();
  const _size normLen = normId.getLength();
  for (uint32 ji = 0; ji < joints.size(); ji++) {
    const structs::string& jointId = joints[ji].id;
    if (jointId.getLength() >= normLen &&
        platf::strcmp(jointId.cstr() + jointId.getLength() - normLen,
                       normCstr) == 0) {
      return ji;
    }
    const structs::string& jointName = joints[ji].name;
    if (jointName == normId || jointName == id) {
      return ji;
    }
    if (!jointName.is_empty()) {
      const _size nameLen = jointName.getLength();
      if (normLen == nameLen &&
          platf::strcmp(normCstr, jointName.cstr()) == 0) {
        return ji;
      }
      if (normLen > nameLen && normCstr[normLen - nameLen - 1] == '_' &&
          platf::strcmp(normCstr + normLen - nameLen, jointName.cstr()) == 0) {
        return ji;
      }
    }
  }

  return cNPOS32;
}

void
armature_ctl::finalize_skeleton()
{
  if (joints.size() == 0) {
    root_joint_index = cNPOS32;
    return;
  }

  if (!skeleton_has_hierarchy(*this)) {
    build_hierarchy_from_joint_ids(*this);
  } else if (root_joint_index == cNPOS32 || root_joint_index >= joints.size()) {
    for (uint32 ji = 0; ji < joints.size(); ++ji) {
      if (joints[ji].parent_joint_index == cNPOS32) {
        root_joint_index = ji;
        break;
      }
    }
  }

  if (root_joint_index != cNPOS32 && root_joint_index < joints.size()) {
    return;
  }

  static const char* kRootNameHints[] = {
    "mixamorig_Hips",
    "Hips",
    "hips",
    "pelvis",
    "root",
  };

  for (uint32 hi = 0; hi < sizeof(kRootNameHints) / sizeof(kRootNameHints[0]);
       ++hi) {
    const uint32* mapped = joints_map[kRootNameHints[hi]];
    if (mapped != NULL) {
      root_joint_index = *mapped;
      return;
    }
  }

  for (uint32 ji = 0; ji < joints.size(); ++ji) {
    const structs::string& jointName = joints[ji].name;
    for (uint32 hi = 0; hi < sizeof(kRootNameHints) / sizeof(kRootNameHints[0]);
         ++hi) {
      if (jointName == kRootNameHints[hi]) {
        root_joint_index = ji;
        return;
      }
    }
  }

  root_joint_index = 0;
}

armature_ctl::armature_joint::armature_joint()
  : parent_joint_index(cNPOS32)
  , ctl(NULL)
  , animation(NULL)
{
  local_transform.identity();
  inv_bind_transform.identity();
}

armature_ctl::armature_joint::~armature_joint() {}

} // namespace scene
