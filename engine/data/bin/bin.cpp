#include "./bin.h"

#include "./../memstore/memstore.h"
#include "./helpers.h"

namespace data {

::scene::scene* bin::repo_scene = NULL;

data::game_object*
bin::construct_scene_object(::scene::scene* sceneobj,
                            data::bin* binobj,
                            const int nodeType,
                            const structs::string& name,
                            const structs::string& id,
                            const int instanceType,
                            const structs::string& instanceTargetId)
{
  static const structs::string defdrwlst = "d";

  if (binobj == NULL || sceneobj == NULL) {
    return NULL;
  }

  // skip on special non-instance types of nodes
  if (nodeType != (int)bin::NODE_TYPE_SCENEOBJ) {
    return NULL;
  }

  data::game_object* newObj =
    new data::game_object(NULL_GOID, data::game_object::OBJTYPE_STATIC, id);

  // switch by instance type and instance id
  switch (instanceType) {
    case (int)bin::SCENEOBJ_MESH:
    case (int)bin::SCENEOBJ_SKINNED_MESH: {
      const bool isSkinnedInstance =
        instanceType == (int)bin::SCENEOBJ_SKINNED_MESH;
      structs::string meshName;
      ::scene::armature_ctl* tCtl = NULL;
      if (isSkinnedInstance) {
        // find the controller
        const structs::string ctlInstanceId = structs::string(
          instanceTargetId.cstr(), 1, instanceTargetId.getLength());
        ::scene::armature_ctl** ttCtl = binobj->controllers[ctlInstanceId];
        ASSERT(ttCtl != NULL);
        tCtl = *ttCtl;

        // find the target skin mesh
        meshName = structs::string(
          tCtl->skin_mesh_name.cstr(), 1, tCtl->skin_mesh_name.getLength() - 5);
        ::scene::visual::mesh** ttMesh = binobj->meshes[meshName];
        // set the mesh-controller ref, if not done so far.
        if (ttMesh != NULL) {
          (*ttMesh)->set_armature_ctl(tCtl);
          tCtl->skin_mesh_ref = (*ttMesh);
        }
      } else {
        meshName = structs::string(
          instanceTargetId.cstr(), 1, instanceTargetId.getLength() - 5);
      }

      ::scene::visual::mesh** ttMesh = binobj->meshes[meshName];
      ASSERT(ttMesh != NULL);

      ::scene::visual::mesh_instance* meshInst =
        new ::scene::visual::mesh_instance(*(*ttMesh));
      if (isSkinnedInstance && tCtl != NULL) {
        meshInst->armature_ctl_instance =
          new ::scene::armature_ctl_instance(tCtl);
      }
      newObj->set(meshInst);

      if ((*ttMesh)->bake_get_collider() != NULL) {
        newObj->set(new geom::proxy_collider((*ttMesh)->bake_get_collider()));
      }

    } break;
    case (int)bin::SCENEOBJ_LIGHT: {
      // return newnode_;//return new ::scene::scene_node(nodeId.cstr());//just an
      // empty for now
    } break;
  }

  // add animations
  /* Old approach:
  structs::string animId = id + "_animation";
  ::scene::animation** animObj = binobj->animations[animId];
  if (animObj != NULL) {
    newObj->animation = *animObj;
  }
  */

  // update object collider
  if (newObj->collider().ref() != NULL) {
    newObj->collider().ref()->update_collider(true);
  }
  return newObj;
}

bin::bin()
  : meshes(structs::hashmap<structs::string, ::scene::visual::mesh*>(32))
  , animations(structs::hashmap<structs::string, ::scene::animation*>(64))
  , controllers(structs::hashmap<structs::string, ::scene::armature_ctl*>(8))
  , scene(NULL)
  , store(NULL)
{
}

bin::~bin()
{
  clear();
}

void
bin::clear()
{
  // delete scene
  mSAFE_DELETE(scene);

  // destroy allocated meshes
  for (int mi = 0; mi < meshes.size(); mi++) {
    auto keyval__ = meshes.keyval(mi);
    mSAFE_DELETE(keyval__.second);
  }

  // destroy allocated animations
  for (int ai = 0; ai < animations.size(); ai++) {
    auto keyval__ = animations.keyval(ai);
    mSAFE_DELETE(keyval__.second);
  }

  // destroy allocated controllers
  for (int ci = 0; ci < controllers.size(); ci++) {
    auto keyval__ = controllers.keyval(ci);
    mSAFE_DELETE(keyval__.second);
  }

  meshes.clear();
  animations.clear();
  controllers.clear();
}

// bin::LOADARGS* bin::loadArgs= NULL;

bool
bin::load(res::stream* binDoc, data::bin* bin)
{
  ASSERT(bin != NULL);
  // ASSERT(bin::loadArgs != NULL);
  // bin::loadArgs->last_boundBin= bin;//bind current bin to args

  // READ MATERIALS
  bin->binToMemstoreMatLookup.clear();
  uint32 nbinmats = 0; // number of materials
  bin_read_number<uint32>(binDoc, &nbinmats, 1);

  for (uint32 mati = 0; mati < nbinmats; mati++) {
    structs::string matName;
    bin_read_string(binDoc, matName);

    if (matName.getLength() == 0) {
      mLOG_FATAL("Material names must have a non-zero length.");
      continue;
    }

    ::scene::visual::material* storeMatRef = NULL;
    int storeMatIndex = -1;
    for (int mi = 0; mi < bin->store->materials_map.size(); mi++) {
      if (bin->store->materials_map.values()[mi] != NULL && // (an empty place)
          platf::strcmp(bin->store->materials_map.values()[mi]->name.cstr(),
                         matName.cstr()) == 0) {
        storeMatRef = bin->store->materials_map.values()[mi];
        storeMatIndex = mi;
      }
    }

    if (storeMatRef == NULL) {
      mLOG_FATAL("Material \"%s\" not properly defined.", matName.cstr());
      continue;
    }

    bin->binToMemstoreMatLookup.push_back(
      bin::bin_material_data(matName, storeMatRef->id));
  }

  // READ GEOMS
  uint32 nmesh = 0; // number of meshes
  bin_read_number<uint32>(binDoc, &nmesh, 1);
  for (uint32 mi = 0; mi < nmesh; mi++) {
    if (!bin_read_mesh_geom(binDoc, bin->meshes, bin))
      return false; // try read mesh
  }
  for (_size mi = 0; mi < bin->meshes.size(); ++mi) {
    ::scene::visual::mesh* mesh = bin->meshes.values()[mi];
    if (mesh != NULL && bin->store != NULL) {
      mesh->binref = bin;
      mesh->storeref = bin->store;
      static_cast<data::memstore_resource*>(mesh)->id = mi;
    }
  }

  // READ ANIMATIONS
  uint32 nanim = 0; // number of animations
  bin_read_number<uint32>(binDoc, &nanim, 1);
  for (uint32 ai = 0; ai < nanim; ai++) {
    if (!bin_read_anim(binDoc, bin->animations))
      return false; // try read
                    // anim
  }
  if (bin->store != NULL) {
    const _size binIdx = bin->store->bin_index(bin);
    for (_size ai = 0; ai < bin->animations.size(); ++ai) {
      ::scene::animation* anim = bin->animations.values()[ai];
      if (anim != NULL) {
        anim->usage_store = bin->store;
        anim->usage_bin_index = binIdx;
        anim->usage_index = ai;
      }
    }
  }

  // READ CONTROLLERS
  uint32 nctrl = 0; // number of controllers
  bin_read_number<uint32>(binDoc, &nctrl, 1);
  for (uint32 ci = 0; ci < nctrl; ci++) {
    ::scene::armature_ctl* armatCtrl = NULL;
    if (!bin_read_ctrl(binDoc, bin->controllers, armatCtrl)) {
      return false; // try read ctrl
    }
    // set controller-mesh relation
    ASSERT(armatCtrl != NULL);
    if (armatCtrl != NULL) {
      for (int mi = 0; mi < bin->meshes.size(); ++mi) {
        structs::string nameStr = "#";
        nameStr += bin->meshes.keys()[mi].cstr();
        nameStr += "-mesh";
        if (nameStr == armatCtrl->skin_mesh_name) {
          bin->meshes.values()[mi]->set_armature_ctl(armatCtrl);
          armatCtrl->skin_mesh_ref = bin->meshes.values()[mi];
        }
      }
    }
  }
  if (bin->store != NULL) {
    const _size binIdx = bin->store->bin_index(bin);
    for (_size ci = 0; ci < bin->controllers.size(); ++ci) {
      ::scene::armature_ctl* ctl = bin->controllers.values()[ci];
      if (ctl != NULL) {
        ctl->usage_store = bin->store;
        ctl->usage_bin_index = binIdx;
        ctl->usage_index = ci;
      }
    }
  }

  // READ scene
  if (bin->id == "repo") {
    ASSERT(false);
  } else {
    structs::string scname_ = bin->id + structs::string("_scene");
    bin->scene = new ::scene::scene(scname_);
  }

  ASSERT(bin->store != NULL);
  bool readSceneRes = false;
  // Whilst reading the scene, nothing should be writtent to mutrab log. The
  // property log should be enabled, when the gameplay starts, in order for the
  // scene schanges to be recorded.
  PROPERTIES_DO_SILENT(
    { readSceneRes = bin_read_scene(binDoc, bin, bin->scene); });
  if (!readSceneRes) {
    return false;
  }

  for (_size ci = 0; ci < bin->controllers.size(); ++ci) {
    ::scene::armature_ctl* ctl = bin->controllers.values()[ci];
    if (ctl != NULL) {
      ctl->finalize_skeleton();
    }
  }

  for (_size ai = 0; ai < bin->animations.size(); ++ai) {
    ::scene::animation* anim = bin->animations.values()[ai];
    if (anim == NULL || anim->targetId.is_empty()) {
      continue;
    }
    structs::string targetId = anim->targetId;
    if (targetId.starts_with("#")) {
      targetId = targetId.substr(1);
    }
    for (_size ci = 0; ci < bin->controllers.size(); ++ci) {
      ::scene::armature_ctl* ctl = bin->controllers.values()[ci];
      if (ctl == NULL) {
        continue;
      }
      const uint32 jointIdx = ctl->find_joint_index_by_id(targetId);
      if (jointIdx != cNPOS32) {
        ctl->joints[jointIdx].animation = anim;
        break;
      }
    }
  }

  // ASSIGN ANIMATIONS TO THEIR TARGETS
  for (uint32 ai = 0; ai < nanim; ai++) {
    ::scene::animation* anim= bin->animations.values()[ai];
    if(anim == NULL) { continue; }
    const structs::string animTargetId= structs::string(".../") + anim->targetId.substr(1, anim->targetId.getLength()-1);
    data::object_query_result queryTarg= bin->scene->query_object(animTargetId);
    // There must be one unique target for now. This can change later.
    if(queryTarg){
      if(queryTarg.query_type == data::object_query_type::OBJQUERY_OBJONLY){
        data::game_object* targObj= bin->scene->get_object_by_id(queryTarg.object_id);
        if(targObj != NULL) {
          targObj->animation= anim;
        }
      }
      else if(queryTarg.query_type == data::object_query_type::OBJQUERY_ARMATURE_JOINT){
        data::game_object* targObj= bin->scene->get_object_by_id(queryTarg.object_id);
        if(queryTarg.armature_joint_index != cNPOS32){
          ::scene::armature_ctl::armature_joint& targJointNode= queryTarg.armature_ptr->joints[queryTarg.armature_joint_index];
          targJointNode.animation= anim;
        }
      }
    }
  }

  return true;
}
} // namespace data

#include "./helpers_impl.h"