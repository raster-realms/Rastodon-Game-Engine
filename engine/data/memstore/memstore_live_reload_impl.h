#ifndef ENGINE_DATA_MEMSTORE_LIVE_RELOAD_IMPL_H_
#define ENGINE_DATA_MEMSTORE_LIVE_RELOAD_IMPL_H_

#include "../../scene/scene.h"
#include "../../scene/armature/armature_ctl_instance.h"
#include "../../scene/visual/meshes/meshinstance.h"

namespace data {

static void
refresh_live_object_tree(data::game_object* obj)
{
  if (obj == NULL) {
    return;
  }

  ::scene::visual::mesh_instance* meshInst =
    mDYN_CAST(::scene::visual::mesh_instance*, obj->drawable_inst().ref());
  if (meshInst != NULL) {
    ::scene::visual::mesh* mesh = meshInst->get_mesh();
    if (meshInst->armature_ctl_instance.ref() != NULL && mesh != NULL) {
      meshInst->armature_ctl_instance->armature_ctl = mesh->get_armature_ctl();
    }
  }

  for (_size ci = 0; ci < obj->child_objects().size(); ++ci) {
    refresh_live_object_tree(obj->child_objects()[ci]);
  }
}

inline void
memstore_refresh_live_consumers_after_reload()
{
  if (::scene::scene::active_scene == NULL) {
    return;
  }
  refresh_live_object_tree(::scene::scene::active_scene->root_object());
}

}

#endif
