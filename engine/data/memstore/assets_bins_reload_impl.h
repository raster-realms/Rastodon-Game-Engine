#include "./assets.h"
#include "./assets_reload_stale_impl.h"

#include "../../data/bin/bin.h"
#include "../../data/objects.h"
#include "../../scene/animations/animation.h"
#include "../../scene/armature/armature_ctl.h"
#include "../../scene/visual/meshes/mesh.h"

namespace data {

static void
bind_bin_mesh(::scene::visual::mesh* mesh, data::bin* bin, const _size meshIdx)
{
  if (mesh == NULL || bin == NULL) {
    return;
  }
  mesh->binref = bin;
  mesh->storeref = bin->store;
  static_cast<data::memstore_resource*>(mesh)->id = meshIdx;
}

static void
bind_bin_animation_entry(::scene::animation* anim,
                         data::bin* bin,
                         const _size animIdx)
{
  if (anim == NULL || bin == NULL || bin->store == NULL) {
    return;
  }
  anim->usage_store = bin->store;
  anim->usage_bin_index = bin->store->bin_index(bin);
  anim->usage_index = animIdx;
}

static void
bind_bin_controller_entry(::scene::armature_ctl* ctl,
                          data::bin* bin,
                          const _size ctlIdx)
{
  if (ctl == NULL || bin == NULL || bin->store == NULL) {
    return;
  }
  ctl->usage_store = bin->store;
  ctl->usage_bin_index = bin->store->bin_index(bin);
  ctl->usage_index = ctlIdx;
}

static void
rebind_bin_armature_skin_meshes(data::bin* bin)
{
  for (_size ci = 0; ci < bin->controllers.size(); ci++) {
    ::scene::armature_ctl* armatCtrl = bin->controllers.values()[ci];
    if (armatCtrl == NULL) {
      continue;
    }
    armatCtrl->skin_mesh_ref = NULL;
    for (_size mi = 0; mi < bin->meshes.size(); ++mi) {
      structs::string nameStr = "#";
      nameStr += bin->meshes.keys()[mi].cstr();
      nameStr += "-mesh";
      if (nameStr == armatCtrl->skin_mesh_name) {
        ::scene::visual::mesh* mesh = bin->meshes.values()[mi];
        mesh->set_armature_ctl(armatCtrl);
        armatCtrl->skin_mesh_ref = mesh;
        break;
      }
    }
  }
}

static void
rebind_bin_controller_joint_animations(data::bin* bin)
{
  if (bin == NULL) {
    return;
  }
  for (_size ci = 0; ci < bin->controllers.size(); ++ci) {
    ::scene::armature_ctl* ctl = bin->controllers.values()[ci];
    if (ctl == NULL) {
      continue;
    }
    for (uint32 ji = 0; ji < ctl->joints.size(); ++ji) {
      ::scene::armature_ctl::armature_joint& joint = ctl->joints[ji];
      joint.ctl = ctl;
      joint.animation = NULL;
      if (joint.id.is_empty()) {
        continue;
      }
      structs::string animId = joint.id;
      animId += "_animation";
      ::scene::animation** animSlot = bin->animations[animId];
      if (animSlot != NULL && *animSlot != NULL) {
        joint.animation = *animSlot;
      }
    }
  }
}

static void
reassign_bin_animations(data::bin* bin)
{
  if (bin == NULL || bin->scene == NULL) {
    return;
  }
  for (_size ai = 0; ai < bin->animations.size(); ++ai) {
    ::scene::animation* anim = bin->animations.values()[ai];
    if (anim == NULL) {
      continue;
    }
    const structs::string animTargetId =
      structs::string(".../") +
      anim->targetId.substr(1, anim->targetId.getLength() - 1);
    data::object_query_result queryTarg =
      bin->scene->query_object(animTargetId);
    if (!queryTarg) {
      continue;
    }
    if (queryTarg.query_type == data::object_query_type::OBJQUERY_OBJONLY) {
      data::game_object* targObj =
        bin->scene->get_object_by_id(queryTarg.object_id);
      if (targObj != NULL) {
        targObj->animation = anim;
      }
    } else if (queryTarg.query_type ==
               data::object_query_type::OBJQUERY_ARMATURE_JOINT) {
      if (queryTarg.armature_joint_index != cNPOS32 &&
          queryTarg.armature_ptr != NULL) {
        ::scene::armature_ctl::armature_joint& targJointNode =
          queryTarg.armature_ptr
            ->joints[queryTarg.armature_joint_index];
        targJointNode.animation = anim;
      }
    }
  }
}

static void
reload_mesh_map_in_place(
  structs::hashmap<structs::string, ::scene::visual::mesh*>& dest,
  structs::hashmap<structs::string, ::scene::visual::mesh*>& src)
{
  structs::hashmap<structs::string, bool> stillPresent(32);
  for (_size si = 0; si < src.size(); ++si) {
    stillPresent.set(src.keys()[si], true);
  }
  mark_absent_resources_stale<::scene::visual::mesh>(dest, stillPresent);

  for (_size si = 0; si < src.size(); ++si) {
    ::scene::visual::mesh* incoming = src.values()[si];
    src.values()[si] = NULL;
    if (incoming == NULL) {
      continue;
    }
    const structs::string& key = src.keys()[si];
    const _size destIdx = dest.find_index(key);
    if (destIdx != cNPOS) {
      ::scene::visual::mesh* existing = dest.values()[destIdx];
      if (existing != NULL) {
        existing->reload_geometry_from(*incoming);
        resource_stale_traits<::scene::visual::mesh>::set_stale(existing, false);
        mSAFE_DELETE(incoming);
      } else {
        dest.values()[destIdx] = incoming;
        resource_stale_traits<::scene::visual::mesh>::set_stale(incoming, false);
      }
    } else {
      dest.set(key, incoming);
      resource_stale_traits<::scene::visual::mesh>::set_stale(incoming, false);
    }
  }
}

static void
reload_animation_map_in_place(
  structs::hashmap<structs::string, ::scene::animation*>& dest,
  structs::hashmap<structs::string, ::scene::animation*>& src)
{
  structs::hashmap<structs::string, bool> stillPresent(32);
  for (_size si = 0; si < src.size(); ++si) {
    stillPresent.set(src.keys()[si], true);
  }
  mark_absent_resources_stale<::scene::animation>(dest, stillPresent);

  for (_size si = 0; si < src.size(); ++si) {
    ::scene::animation* incoming = src.values()[si];
    src.values()[si] = NULL;
    if (incoming == NULL) {
      continue;
    }
    const structs::string& key = src.keys()[si];
    const _size destIdx = dest.find_index(key);
    if (destIdx != cNPOS) {
      ::scene::animation* existing = dest.values()[destIdx];
      if (existing != NULL) {
        existing->reload_from(*incoming);
        mSAFE_DELETE(incoming);
      } else {
        dest.values()[destIdx] = incoming;
        incoming->is_stale = false;
      }
    } else {
      dest.set(key, incoming);
      incoming->is_stale = false;
    }
  }
}

static void
reload_controller_map_in_place(
  structs::hashmap<structs::string, ::scene::armature_ctl*>& dest,
  structs::hashmap<structs::string, ::scene::armature_ctl*>& src)
{
  structs::hashmap<structs::string, bool> stillPresent(32);
  for (_size si = 0; si < src.size(); ++si) {
    stillPresent.set(src.keys()[si], true);
  }
  mark_absent_resources_stale<::scene::armature_ctl>(dest, stillPresent);

  for (_size si = 0; si < src.size(); ++si) {
    ::scene::armature_ctl* incoming = src.values()[si];
    src.values()[si] = NULL;
    if (incoming == NULL) {
      continue;
    }
    const structs::string& key = src.keys()[si];
    const _size destIdx = dest.find_index(key);
    if (destIdx != cNPOS) {
      ::scene::armature_ctl* existing = dest.values()[destIdx];
      if (existing != NULL) {
        existing->reload_from(*incoming);
        mSAFE_DELETE(incoming);
      } else {
        dest.values()[destIdx] = incoming;
        incoming->is_stale = false;
      }
    } else {
      dest.set(key, incoming);
      incoming->is_stale = false;
    }
  }
}

void
finalize_bin_merge(data::bin* target)
{
  if (target == NULL) {
    return;
  }
  rebind_bin_armature_skin_meshes(target);
  rebind_bin_controller_joint_animations(target);
  reassign_bin_animations(target);
}

static void
release_temp_loader_bin(data::bin* bin)
{
  if (bin == NULL) {
    return;
  }
  mSAFE_DELETE(bin->scene);
  bin->scene = NULL;
  for (_size mi = 0; mi < bin->meshes.size(); ++mi) {
    ::scene::visual::mesh* mesh = bin->meshes.values()[mi];
    mSAFE_DELETE(mesh);
  }
  for (_size ai = 0; ai < bin->animations.size(); ++ai) {
    mSAFE_DELETE(bin->animations.values()[ai]);
  }
  for (_size ci = 0; ci < bin->controllers.size(); ++ci) {
    mSAFE_DELETE(bin->controllers.values()[ci]);
  }
  bin->meshes.clear();
  bin->animations.clear();
  bin->controllers.clear();
  bin->binToMemstoreMatLookup.clear();
}

bool
load_bin_from_disk(const structs::string& diskPath, data::bin* bin)
{
  if (bin == NULL || diskPath.is_empty()) {
    return false;
  }
  platf::file_ifc* fil_ = platf::openFile(diskPath.cstr(), "rb");
  if (fil_ == NULL) {
    mLOG(platf::log_type::ERROR,
         "Bin file not found: \"%s\".",
         diskPath.cstr());
    return false;
  }
  res::stream* fstream = new res::stream(fil_);
  fstream->set_pos(0);
  const bool loadBinRes = bin::load(fstream, bin);
  mSAFE_DELETE(fstream);
  discardFile(fil_);
  if (!loadBinRes) {
    mLOG(platf::log_type::ERROR,
         "Failed to load bin \"%s\".",
         diskPath.cstr());
    return false;
  }
  for (_size mi = 0; mi < bin->meshes.size(); ++mi) {
    bind_bin_mesh(bin->meshes.values()[mi], bin, mi);
  }
  for (_size ai = 0; ai < bin->animations.size(); ++ai) {
    bind_bin_animation_entry(bin->animations.values()[ai], bin, ai);
  }
  for (_size ci = 0; ci < bin->controllers.size(); ++ci) {
    bind_bin_controller_entry(bin->controllers.values()[ci], bin, ci);
  }
  return true;
}

bool
merge_bin_from_loaded(data::bin* target, data::bin* loaded)
{
  if (target == NULL || loaded == NULL) {
    return false;
  }

  mSAFE_DELETE(loaded->scene);
  loaded->scene = NULL;

  reload_mesh_map_in_place(target->meshes, loaded->meshes);
  reload_animation_map_in_place(target->animations, loaded->animations);
  reload_controller_map_in_place(target->controllers, loaded->controllers);

  for (_size mi = 0; mi < target->meshes.size(); ++mi) {
    bind_bin_mesh(target->meshes.values()[mi], target, mi);
  }
  for (_size ai = 0; ai < target->animations.size(); ++ai) {
    bind_bin_animation_entry(target->animations.values()[ai], target, ai);
  }
  for (_size ci = 0; ci < target->controllers.size(); ++ci) {
    bind_bin_controller_entry(target->controllers.values()[ci], target, ci);
  }

  target->binToMemstoreMatLookup.clear();
  for (_size li = 0; li < loaded->binToMemstoreMatLookup.size(); ++li) {
    target->binToMemstoreMatLookup.push_back(
      loaded->binToMemstoreMatLookup[li]);
  }
  loaded->binToMemstoreMatLookup.clear();

  finalize_bin_merge(target);

  release_temp_loader_bin(loaded);
  return true;
}

bool
reapply_bin_json_config(const structs::string& binId,
                        data::json::object& assetsObj,
                        data::bin* bin,
                        const asset_load_args& largs)
{
  if (assetsObj["bins"].type() == data::json::value::TYPE_NIL) {
    return true;
  }
  data::json::array& binsArr = assetsObj["bins"].unwrap<data::json::array>();
  for (int bi = 0; bi < binsArr.size(); bi++) {
    data::json::object& binobj = binsArr[bi].unwrap<data::json::object>();
    structs::string& binname = binobj["id"].unwrap<structs::string>();
    if (binname != binId) {
      continue;
    }
    load_bin_meshes(binobj, bin, largs);
    finalize_bin_merge(bin);
    return true;
  }
  return true;
}

bool
reapply_bin_json_config_from_assets_file(const structs::string& binId,
                                         data::bin* bin,
                                         const asset_load_args& largs)
{
  if (largs.parent_filename.is_empty()) {
    return true;
  }
  const structs::string assetsPath =
    resolve_asset_full_filename(largs.parent_filename, largs);
  if (!platf::fileExists(assetsPath.cstr())) {
    mLOG(platf::log_type::WARNING,
         "Assets file \"%s\" not found for bin \"%s\" mesh config.",
         assetsPath.cstr(),
         binId.cstr());
    return false;
  }
  data::json::object* assetsObj = NULL;
  data::json::parse_file(assetsPath.cstr(), assetsObj);
  if (assetsObj == NULL) {
    return false;
  }
  const bool res = reapply_bin_json_config(binId, *assetsObj, bin, largs);
  mSAFE_DELETE(assetsObj);
  return res;
}

}
