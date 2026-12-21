#include <GL/glew.h>

#include "../../geom/transform.h"
#include "./helpers.h"

namespace data {

struct scene_node_ctx {
  int nodeType;
  structs::string nodeName;
  structs::string nodeId;
  int instanceType;
  structs::string instanceId;
  math::mat4 transf;
  uint32 numChildNodes;
};

void bin_read_scene_nod_params(res::stream* binstream,
                               scene_node_ctx& outSceneNodeCtx) {
  // read node type
  outSceneNodeCtx.nodeType = -1;
  bin_read_number<int>(binstream, &outSceneNodeCtx.nodeType, 1);
  ASSERT(outSceneNodeCtx.nodeType != -1);

  // read node name
  bin_read_string(binstream, outSceneNodeCtx.nodeName);

  // read node id
  bin_read_string(binstream, outSceneNodeCtx.nodeId);

  // read instance type
  outSceneNodeCtx.instanceType = -1;
  bin_read_number<int>(binstream, &outSceneNodeCtx.instanceType, 1);

  // read instance target id
  bin_read_string(binstream, outSceneNodeCtx.instanceId);

  // read node parent space transform
  outSceneNodeCtx.transf.identity();
  bin_read_number<float>(binstream, &outSceneNodeCtx.transf.e00, 16);
  // if(&obj_->transform() == NULL)

  // read number of child nodes
  outSceneNodeCtx.numChildNodes = 0;
  bin_read_number<uint32>(binstream, &outSceneNodeCtx.numChildNodes, 1);
}

bool bin_skip_armature_node_tree(res::stream* binstream) {
  scene_node_ctx nodeParams;
  bin_read_scene_nod_params(binstream, nodeParams);
  for (uint32 chi = 0; chi < nodeParams.numChildNodes; ++chi) {
    if (!bin_skip_armature_node_tree(binstream)) {
      return false;
    }
  }
  return true;
}

bool bin_read_armature_node(
    res::stream* binstream, data::bin* binobj, ::scene::scene* scene,
    ::scene::armature_ctl* ctl,
    ::scene::armature_ctl::armature_joint* parentJoint = NULL) {
  if (binstream == NULL || binobj == NULL || scene == NULL) {
    ASSERT(false);
    return false;
  }
  if (ctl == NULL) {
    return false;
  }

  scene_node_ctx nodeParams;
  bin_read_scene_nod_params(binstream, nodeParams);

  uint32 jointIndex = ctl->find_joint_index_by_id(nodeParams.nodeId);
  if (jointIndex == cNPOS32) {
    for (uint32 chi = 0; chi < nodeParams.numChildNodes; ++chi) {
      if (!bin_read_armature_node(binstream, binobj, scene, ctl,
                                  parentJoint)) {
        return false;
      }
    }
    return true;
  }
  ::scene::armature_ctl::armature_joint* jointObj = &ctl->joints[jointIndex];
  jointObj->local_transform = nodeParams.transf;
  ASSERT(jointIndex == jointObj->index);
  if (parentJoint == NULL) {
    ctl->root_joint_index = jointIndex;
    jointObj->parent_joint_index = cNPOS32;
  } else {
    parentJoint->child_joint_indices.push_back(jointIndex);
    jointObj->parent_joint_index = parentJoint->index;
  }

  // add animations
  structs::string animId = nodeParams.nodeId + "_animation";
  ::scene::animation** animObj = binobj->animations[animId];
  if (animObj != NULL) {
    jointObj->animation = *animObj;
  }

  for (uint32 chi = 0; chi < nodeParams.numChildNodes; ++chi) {
    if (!bin_read_armature_node(binstream, binobj, scene, ctl, jointObj)) {
      return false;
    }
  }
  return true;
}

bool bin_read_scene_node(res::stream* binstream, data::bin* binobj,
                         ::scene::scene* scene,
                         data::game_object* parentObj = NULL) {
  if (binstream == NULL || binobj == NULL || scene == NULL) {
    ASSERT(false);
    return false;
  }

  scene_node_ctx nodeParams;
  bin_read_scene_nod_params(binstream, nodeParams);

  // try read scene obj
  data::game_object* gameObj = bin::construct_scene_object(
      scene, binobj, nodeParams.nodeType, nodeParams.nodeName,
      nodeParams.nodeId, nodeParams.instanceType, nodeParams.instanceId);
  if (gameObj != NULL) {
    // (the objects are updated when the scene is read)
    scene->add_game_object(gameObj, true);

    if (parentObj != NULL) {
      parentObj->add_child_node(gameObj, false);
    } else {
      scene->root_object()->add_child_node(gameObj, false);
    }

    gameObj->set_alive(true, true);

    // set transform
    gameObj->set(new geom::transform(math::basis(nodeParams.transf)), true,
                 true);
  }
  // try read armature ctl node
  ::scene::armature_ctl* ctl = NULL;
  if (gameObj == NULL &&
      nodeParams.nodeType == data::bin::NODE_TYPE_ARMATURE_CTL) {
    // find the controller

    for (int ci = 0; ci < binobj->controllers.size(); ++ci) {
      ::scene::armature_ctl* testCtl = binobj->controllers.values()[ci];
      structs::string ctlNodeId = nodeParams.nodeId;
      if (!ctlNodeId.is_empty() && ctlNodeId.starts_with("#")) {
        ctlNodeId = ctlNodeId.substr(1);
      }
      if (platf::strcmp(testCtl->name.cstr(), ctlNodeId.cstr()) == 0 ||
          platf::strcmp(testCtl->id.cstr(), ctlNodeId.cstr()) == 0 ||
          platf::strcmp(testCtl->name.cstr(), nodeParams.nodeId.cstr()) == 0) {
        ctl = testCtl;
        ctl->local_transform = nodeParams.transf;
        break;
      }
    }
  }

  // read child nodes
  for (uint32 chi = 0; chi < nodeParams.numChildNodes; ++chi) {
    if (gameObj == NULL && ctl != NULL) {
      if (!bin_read_armature_node(binstream, binobj, scene, ctl, NULL)) {
        return false;
      }
    } else {
      if (!bin_read_scene_node(binstream, binobj, scene, gameObj)) {
        return false;
      }
    }
  }
  return true;
}

bool bin_read_scene(res::stream* binstream, data::bin* binobj,
                     ::scene::scene* scene) {
  ASSERT(scene != NULL);

  // read scene name
  structs::string sceneName;
  bin_read_string(binstream, sceneName);

  // read the number of root scene nodes
  uint32 nnodes = 0;
  bin_read_number<uint32>(binstream, &nnodes, 1);
  ASSERT(nnodes > 0);

  // read root scene nodes
  for (uint32 ni = 0; ni < nnodes; ni++) {
    if (!bin_read_scene_node(binstream, binobj, scene)) {
      return false;
    }
  }

  scene->static_collider_tree.force_update(0.0f);
  scene->dynamic_collider_tree.force_update(0.0f);

  // set bin
  scene->binref = binobj;

  // update scene trees
  scene->static_collider_tree.force_update(0.0f);
  scene->dynamic_collider_tree.force_update(0.0f);

  return true;
}

}  // namespace data