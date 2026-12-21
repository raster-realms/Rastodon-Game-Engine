#include "./object.h"

#include "../../game/game.h"
#include "../../geom.h"
#include "../../geom/collisions/aabbtree.h"
#include "../../geom/spline/path_follower.h"
#include "../../geom/nav/nav_mesh.h"
#include "../../geom/spline/spline_ctl.h"
#include "../../geom/transform.h"
#include "../../physics.h"
#include "../../scene.h"

#include "../../scene/controller.h"
#include "../../scene/visual/debug/functions.h"
#include "../objects/og/og_instance.h"
#include "./../json/jsmnpp.h"
#include "./animator.h"
#include "./components.h"
#include "./properties_map.h"

#include "../../scene/lights/lightctl.h"
#include "../../scene/visual/effects/decal_spawner.h"
#include "../../scene/visual/effects/gi_probe_grid.h"
#include "../../scene/visual/effects/particle_emitter.h"
#include "../../scene/visual/effects/trail_renderer.h"
#include "../../scene/visual/meshes/billboard.h"
#include "../../scene/visual/meshes/meshinstance.h"

#include "../../structs/functions.h"


#define mSAFE_CALL_COMPONENT(comp, rhs)                                        \
  if (comp.ref() != NULL) {                                                    \
    rhs;                                                                       \
  }

namespace data {

game_object*
game_object::get_from_id(const g_object_id& id)
{
  if (id.i == cNPOS && id.graph != NULL) {
    return id.graph->root_object();
  }
  if (id.graph == NULL || id.i == cNPOS) {
    return NULL;
  }
  ASSERT(id.i < id.graph->objects().size());
  return id.graph->objects()[id.i];
}

} // namespace data

#include "./object_physics.h"
#include "./object_json_impl.h"

namespace data {

game_object::game_object(const g_object_id& oid,
                         game_obj_type typ,
                         const structs::string& objname,
                         bool persistent)
  : data::objects_graph_element(data::g_type::GTYPE_OBJECT,
                                oid.as_gid(),
                                persistent)
  , graphs::node()
  , m_name(objname)
  , m_parent_id(NULL_GOID)
  , animation(NULL)
  , object_type(typ)
  , skip_update_call(false)
{}

game_object::game_object(const game_object& oth)
  : data::objects_graph_element(
      data::g_type::GTYPE_OBJECT,
      g_id(NULL_GOID.i, data::g_type::GTYPE_OBJECT, oth.id.graph),
      oth.m_life_state.is_persistent)
  , graphs::node()
  , m_name(oth.m_name)
  , m_parent_id(NULL_GOID)
  , animation(oth.animation /*Not really sure about this*/)
  , object_type(oth.object_type)
  , skip_update_call(false)
{
  // TODO: this I guess shouldn't always be the case
  // if(oth.id.second != NULL) { oth.id.second->add_game_object(this); }

  const bool skipOnNodeChanged =
    true; // Skip calling on_node_changed, until the last set.
  mSAFE_CALL_COMPONENT(oth.m_collider,
                       set(oth.m_collider->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_drawable_instance,
    set(oth.m_drawable_instance->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_scene_node, set(oth.m_scene_node->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_camera_ctl, set(oth.m_camera_ctl->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_transform,
                       set(oth.m_transform->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_spline_ctl,
                       set(oth.m_spline_ctl->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_path_follower,
    set(oth.m_path_follower->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_nav_mesh,
    set(oth.m_nav_mesh->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_controller, set(oth.m_controller->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_og_instance,
    set(oth.m_og_instance->clone(), true, skipOnNodeChanged););

  mSAFE_CALL_COMPONENT(oth.m_light_ctl,
                       set(oth.m_light_ctl->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_trigger,
                       set(oth.m_trigger->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_decal_spawner,
    set(oth.m_decal_spawner->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_sound_ctl,
                       set(oth.m_sound_ctl->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_sound_listener,
    set(oth.m_sound_listener->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_animator,
                       set(oth.m_animator->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_trail_renderer,
    set(oth.m_trail_renderer->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_particle_emitter,
    set(oth.m_particle_emitter->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_gi_probe_grid,
    set(oth.m_gi_probe_grid->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_properties_map,
                       set(oth.m_properties_map->clone(), true, skipOnNodeChanged););
}

game_object::~game_object()
{
  // the og while this object is whole: its objects leave the child list
  if (m_og_instance.ref() != NULL) {
    m_og_instance->ctx = NULL;
    m_og_instance = sp<data::og_instance>(NULL);
  }
  clear();
  // dead by now, but still listed in the graph
  while (m_links.size() > 0) {
    m_links.peek_back()->detach(this);
  }
}

void
game_object::assign_from(const game_object& oth)
{
  set_alive(false, true);

  const bool skipOnNodeChanged =
    true; // Skip calling on_node_changed, until the last set.
  mSAFE_CALL_COMPONENT(oth.m_collider,
                       set(oth.m_collider->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_drawable_instance,
    set(oth.m_drawable_instance->clone(), true, skipOnNodeChanged););
  /*
  mSAFE_CALL_COMPONENT(
    oth.m_scene_node, set(oth.m_scene_node->clone(), true, skipOnNodeChanged););
  */
  mSAFE_CALL_COMPONENT(
    oth.m_camera_ctl, set(oth.m_camera_ctl->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_transform,
                       set(oth.m_transform->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_spline_ctl,
                       set(oth.m_spline_ctl->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_path_follower,
    set(oth.m_path_follower->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_nav_mesh,
    set(oth.m_nav_mesh->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_controller, set(oth.m_controller->clone(), true, skipOnNodeChanged););

  mSAFE_CALL_COMPONENT(oth.m_light_ctl,
                       set(oth.m_light_ctl->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_trigger,
                       set(oth.m_trigger->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_decal_spawner,
    set(oth.m_decal_spawner->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_sound_ctl,
                       set(oth.m_sound_ctl->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_sound_listener,
    set(oth.m_sound_listener->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_animator,
                       set(oth.m_animator->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_trail_renderer,
    set(oth.m_trail_renderer->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_particle_emitter,
    set(oth.m_particle_emitter->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(
    oth.m_gi_probe_grid,
    set(oth.m_gi_probe_grid->clone(), true, skipOnNodeChanged););
  mSAFE_CALL_COMPONENT(oth.m_properties_map,
                       set(oth.m_properties_map->clone(), true, skipOnNodeChanged););

  if (id.graph != NULL) {
    id.graph->on_post_object_changed(this);
  }
  set_alive(true, true); // rebive the patient, after this complicated operation.

  transform()->recompute_transform(false);
}

void
game_object::clear()
{
  // delete
  soft_delete_object();
  // set_alive_state(false);

  // unregister all components
  unset(component_type::COMP_COLLIDER);
  unset(component_type::COMP_PHYS_BODY);
  unset(component_type::COMP_DRAWABLE_INST);
  unset(component_type::COMP_SCENE_NODE);
  unset(component_type::COMP_CAMERACTL);
  unset(component_type::COMP_TRANSFORM);
  unset(component_type::COMP_SPLINE);
  unset(component_type::COMP_PATH_FOLLOWER);
  unset(component_type::COMP_NAV_MESH);
  unset(component_type::COMP_CONTROLLER);
  unset(component_type::COMP_OG_INST);

  unset(component_type::COMP_LIGHTCTL);
  unset(component_type::COMP_TRIGGER);
  unset(component_type::COMP_DECALSPAWNER);
  unset(component_type::COMP_SOUNDCTL);
  unset(component_type::COMP_SOUNDLISTENER);
  unset(component_type::COMP_ANIMATOR);
  unset(component_type::COMP_TRAIL_RENDERER);
  unset(component_type::COMP_PARTICLE_EMITTER);
  unset(component_type::COMP_GI_PROBE_GRID);
  unset(component_type::COMP_PROPS_LIST);
}

game_object*
game_object::copy(const bool inclchild, data::objects_graph* to)
{
  if (id.graph == NULL) {
    ASSERT(false);
    return NULL;
  }

  game_object* res = NULL;
  if (og_instance().ref() != NULL) {
    data::og_instance* clonedInst = og_instance()->clone();
    res = new data::game_object();
    res->set(clonedInst, true);
    if (to != NULL) {
      res->id.graph = to;
      to->add_game_object(res);
    } else {
      res->id = data::g_object_id(0, clonedInst);
    }
    mSAFE_CALL_COMPONENT(m_scene_node,
                         res->set(m_scene_node->clone(), true));
    clonedInst->duplicate_from(*og_instance().ref());
  } else {
    res = clone();
    res->id.graph = to;

    if (res->id.graph != NULL) {
      res->id.graph->add_game_object(res);
    }
  }

  ASSERT(res != NULL);
  if (res == NULL) {
    return NULL;
  }

  if (name().getLength() > 0) {
    structs::string newObjName = res->name();
    if (res->id.graph != NULL) {
      newObjName = res->id.graph->generate_new_object_name(newObjName);
    }
    res->set_name(newObjName);
  }

  res->set(transform().ref()->clone());

  // The links code below needs to be revised.
  // Copy links.
  for (int li = 0; li < m_links.size(); ++li) {
    data::object_link* link = m_links[li];
    if (link->is_alive()) {
      data::object_link* clonedLink = link->clone();
      ASSERT(clonedLink->m_id_A == id || clonedLink->m_id_B == id);
      if (clonedLink->m_id_A == id) {
        clonedLink->m_id_A = res->id;
      } else {
        clonedLink->m_id_B = res->id;
      }
      res->id.graph->add_object_link(clonedLink);
      clonedLink->set_alive(true);
    }
  }

  if (inclchild) {
    for (int chi = 0; chi < child_objects().size(); chi++) {
      data::game_object* orig_ = child_objects()[chi];

      // copy child, only if not from an object graph instance
      if (!is_true_child_obj(chi)) {
        continue;
      }
      data::game_object* node__ = orig_->copy(inclchild);
      if (node__ == NULL) {
        continue;
      }

      // ensure that the child node is in the same game object collection as the
      // parent
      node__->id.graph = to;
      if (node__->id.graph != NULL) {
        const structs::string newObjName =
          node__->id.graph->generate_new_object_name(node__->name());
        node__->id.graph->add_game_object(node__);
      }
      res->add_child_node(node__);
    }
  }

  return res;
}

#define SET_COMP_FUNC_(comptype, compclass, classprop)                         \
  void game_object::set(const sp<compclass>& entity,                           \
                        const bool regent,                                     \
                        const bool skip_node_changed)                          \
  {                                                                            \
    if (classprop.ref() != NULL) {                                             \
      unset(comptype);                                                         \
    }                                                                          \
    if (classprop.ref() != entity.ref()) {                                     \
      classprop = entity;                                                      \
      if (!skip_node_changed) {                                                \
        on_post_elem_changed();                                                \
      }                                                                        \
    }                                                                          \
    reg_entity(entity.ref(), regent);                                          \
  }

SET_COMP_FUNC_(component_type::COMP_COLLIDER, geom::collider, m_collider)
SET_COMP_FUNC_(component_type::COMP_PHYS_BODY, physics::body, m_physics_body)
SET_COMP_FUNC_(component_type::COMP_DRAWABLE_INST,
               ::scene::visual::drawable_instance,
               m_drawable_instance)
SET_COMP_FUNC_(component_type::COMP_SCENE_NODE, ::scene::scene_node, m_scene_node)
SET_COMP_FUNC_(component_type::COMP_CAMERACTL, ::scene::camera_ctl, m_camera_ctl)
SET_COMP_FUNC_(component_type::COMP_TRANSFORM, geom::transform, m_transform)
SET_COMP_FUNC_(component_type::COMP_SPLINE, geom::spline::spline_ctl, m_spline_ctl)
SET_COMP_FUNC_(component_type::COMP_PATH_FOLLOWER,
               geom::spline::path_follower,
               m_path_follower)
SET_COMP_FUNC_(component_type::COMP_NAV_MESH,
               geom::nav::nav_mesh,
               m_nav_mesh)
SET_COMP_FUNC_(component_type::COMP_CONTROLLER, ::scene::controller, m_controller)
SET_COMP_FUNC_(component_type::COMP_OG_INST, data::og_instance, m_og_instance)

SET_COMP_FUNC_(component_type::COMP_LIGHTCTL, ::scene::light_ctl, m_light_ctl)
SET_COMP_FUNC_(component_type::COMP_TRIGGER, ::scene::trigger, m_trigger)
SET_COMP_FUNC_(component_type::COMP_DECALSPAWNER,
               ::scene::visual::effects::decal_spawner,
               m_decal_spawner);
SET_COMP_FUNC_(component_type::COMP_SOUNDCTL, ::scene::sound_ctl, m_sound_ctl)
SET_COMP_FUNC_(component_type::COMP_SOUNDLISTENER,
               ::scene::sound_listener,
               m_sound_listener)
SET_COMP_FUNC_(component_type::COMP_ANIMATOR, data::animator, m_animator)
SET_COMP_FUNC_(component_type::COMP_TRAIL_RENDERER,
               ::scene::visual::effects::trail_renderer,
               m_trail_renderer)
SET_COMP_FUNC_(component_type::COMP_PARTICLE_EMITTER,
               ::scene::visual::effects::particle_emitter,
               m_particle_emitter)
SET_COMP_FUNC_(component_type::COMP_GI_PROBE_GRID,
               ::scene::visual::effects::gi_probe_grid_ctl,
               m_gi_probe_grid)
SET_COMP_FUNC_(component_type::COMP_PROPS_LIST, data::properties_map, m_properties_map)

#undef SET_COMP_FUNC_

#define UNSET_COMP_(obj_, type_)                                               \
  if (obj_.ref() == NULL) {                                                    \
    return;                                                                    \
  }                                                                            \
  if (obj_->ctx == this) {                                                     \
    obj_->ctx = NULL;                                                          \
  }                                                                            \
  if (!hard) {                                                                 \
    return;                                                                    \
  }                                                                            \
  obj_ = sp<type_>(NULL);

void
game_object::unset(component_type comptype, bool hard)
{
  switch (comptype) {
    case component_type::COMP_COLLIDER: {
      UNSET_COMP_(m_collider, geom::collider);
    } break;
    case component_type::COMP_PHYS_BODY: {
      UNSET_COMP_(m_physics_body, physics::body);
    } break;
    case component_type::COMP_DRAWABLE_INST: {
      UNSET_COMP_(m_drawable_instance, ::scene::visual::drawable_instance);
    } break;
    case component_type::COMP_SCENE_NODE: {
      UNSET_COMP_(m_scene_node, ::scene::scene_node);
    } break;
    case component_type::COMP_CAMERACTL: {
      UNSET_COMP_(m_camera_ctl, ::scene::camera_ctl);
    } break;
    case component_type::COMP_TRANSFORM: {
      UNSET_COMP_(m_transform, geom::transform);
    } break;
    case component_type::COMP_SPLINE: {
      UNSET_COMP_(m_spline_ctl, geom::spline::spline_ctl);
    } break;
    case component_type::COMP_PATH_FOLLOWER: {
      UNSET_COMP_(m_path_follower, geom::spline::path_follower);
    } break;
    case component_type::COMP_NAV_MESH: {
      UNSET_COMP_(m_nav_mesh, geom::nav::nav_mesh);
    } break;
    case component_type::COMP_CONTROLLER: {
      UNSET_COMP_(m_controller, ::scene::controller);
    } break;
    case component_type::COMP_OG_INST: {
      UNSET_COMP_(m_og_instance, data::og_instance);
    } break;
    case component_type::COMP_LIGHTCTL: {
      if (m_light_ctl.ref() != NULL) {
        m_light_ctl->uninit();
      }
      UNSET_COMP_(m_light_ctl, ::scene::light_ctl);
    } break;
    case component_type::COMP_TRIGGER: {
      UNSET_COMP_(m_trigger, ::scene::trigger);
    } break;
    case component_type::COMP_DECALSPAWNER: {
      if (m_decal_spawner.ref() != NULL) {
        m_decal_spawner->uninit();
      }
      UNSET_COMP_(m_decal_spawner, ::scene::visual::effects::decal_spawner);
    } break;
    case component_type::COMP_SOUNDCTL: {
      UNSET_COMP_(m_sound_ctl, ::scene::sound_ctl);
    } break;
    case component_type::COMP_SOUNDLISTENER: {
      UNSET_COMP_(m_sound_listener, ::scene::sound_listener);
    } break;
    case component_type::COMP_ANIMATOR: {
      UNSET_COMP_(m_animator, data::animator);
    } break;
    case component_type::COMP_TRAIL_RENDERER: {
      if (m_trail_renderer.ref() != NULL) {
        m_trail_renderer->uninit();
      }
      UNSET_COMP_(m_trail_renderer, ::scene::visual::effects::trail_renderer);
    } break;
    case component_type::COMP_PARTICLE_EMITTER: {
      if (m_particle_emitter.ref() != NULL) {
        m_particle_emitter->uninit();
      }
      UNSET_COMP_(m_particle_emitter, ::scene::visual::effects::particle_emitter);
    } break;
    case component_type::COMP_GI_PROBE_GRID: {
      if (m_gi_probe_grid.ref() != NULL) {
        m_gi_probe_grid->uninit();
      }
      UNSET_COMP_(m_gi_probe_grid, ::scene::visual::effects::gi_probe_grid_ctl);
    } break;
    case component_type::COMP_PROPS_LIST: {
      UNSET_COMP_(m_properties_map, data::properties_map);
    } break;
  }
}
#undef UNSET_COMP_

// updates

void
game_object::update(const float dt, bool recurse)
{
  if (skip_update_call == true) {
    return;
  }
  if (!is_alive()) {
    return;
  }

  mSAFE_CALL_COMPONENT(m_transform, m_transform->update(dt));

  mSAFE_CALL_COMPONENT(m_og_instance, m_og_instance->update(dt));

  mSAFE_CALL_COMPONENT(m_animator, m_animator->update(dt));
  mSAFE_CALL_COMPONENT(m_trail_renderer, m_trail_renderer->update(dt));
  mSAFE_CALL_COMPONENT(m_particle_emitter, m_particle_emitter->update(dt));
  mSAFE_CALL_COMPONENT(m_gi_probe_grid, m_gi_probe_grid->update(dt));
  mSAFE_CALL_COMPONENT(m_drawable_instance, m_drawable_instance->update(dt));
  mSAFE_CALL_COMPONENT(m_collider, m_collider->update(dt));

  mSAFE_CALL_COMPONENT(m_trigger, m_trigger->update(dt));

  mSAFE_CALL_COMPONENT(m_camera_ctl, m_camera_ctl->update(dt));
  mSAFE_CALL_COMPONENT(m_light_ctl, m_light_ctl->update(dt));
  mSAFE_CALL_COMPONENT(m_decal_spawner, m_decal_spawner->update(dt));
  mSAFE_CALL_COMPONENT(m_sound_ctl, m_sound_ctl->update(dt));
  mSAFE_CALL_COMPONENT(m_sound_listener, m_sound_listener->update(dt));
  mSAFE_CALL_COMPONENT(m_spline_ctl, m_spline_ctl->update(dt));
  mSAFE_CALL_COMPONENT(m_controller, m_controller->update(dt));

  // recurse
  if (!recurse) {
    return;
  }
  bool allChildAreSkipped = true;
  for (int chi = 0; chi < child_objects().size(); chi++) {
    data::game_object* obj_ = child_objects()[chi];
    if (obj_ != NULL) {
      if (obj_->skip_update_call == true) {
        continue;
      }
      allChildAreSkipped = false;
      obj_->update(dt, recurse);
    }
  }

  const bool hasBillboardDrawable =
    m_drawable_instance.ref() != NULL &&
    mDYN_CAST(::scene::visual::billboard*, m_drawable_instance.ref()) != NULL;
  if (m_og_instance.ref() == NULL && object_type != OBJTYPE_ANIM_MOVING &&
      m_particle_emitter.ref() == NULL &&
      m_decal_spawner.ref() == NULL &&
      m_trail_renderer.ref() == NULL &&
      !hasBillboardDrawable &&
      (child_objects().size() == 0 || allChildAreSkipped)) {
    skip_update_call = true;
  }
}

void
game_object::paused_update(bool recurse)
{
  if (!is_alive()) {
    return;
  }

  mSAFE_CALL_COMPONENT(m_transform, m_transform->paused_update());

  mSAFE_CALL_COMPONENT(m_og_instance, m_og_instance->paused_update());

  mSAFE_CALL_COMPONENT(m_drawable_instance,
                       m_drawable_instance->paused_update());
  mSAFE_CALL_COMPONENT(m_collider, m_collider->paused_update());

  mSAFE_CALL_COMPONENT(m_trigger, m_trigger->paused_update());

  mSAFE_CALL_COMPONENT(m_camera_ctl, m_camera_ctl->paused_update());

  mSAFE_CALL_COMPONENT(m_light_ctl, m_light_ctl->paused_update());
  mSAFE_CALL_COMPONENT(m_decal_spawner, m_decal_spawner->paused_update());
  mSAFE_CALL_COMPONENT(m_sound_ctl, m_sound_ctl->paused_update());
  mSAFE_CALL_COMPONENT(m_sound_listener, m_sound_listener->paused_update());
  mSAFE_CALL_COMPONENT(m_animator, m_animator->paused_update());
  mSAFE_CALL_COMPONENT(m_trail_renderer, m_trail_renderer->paused_update());
  mSAFE_CALL_COMPONENT(m_particle_emitter, m_particle_emitter->paused_update());
  mSAFE_CALL_COMPONENT(m_gi_probe_grid, m_gi_probe_grid->paused_update());

  mSAFE_CALL_COMPONENT(m_spline_ctl, m_spline_ctl->paused_update());

  mSAFE_CALL_COMPONENT(m_controller, m_controller->paused_update());

  // recurse
  if (!recurse) {
    return;
  }
  for (int chi = 0; chi < child_objects().size(); chi++) {
    data::game_object* obj_ = child_objects()[chi];
    if (obj_ != NULL) {
      ((data::game_object*)obj_)->paused_update(recurse);
    }
  }
}

#ifdef ENV_MODE_DEBUG
_size
game_object::pick_scene_id() const
{
  data::objects_graph* graph = id.graph;
  if (graph != NULL) {
    data::og_instance* ogInst = mDYN_CAST(data::og_instance*, graph);
    if (ogInst != NULL && ogInst->ctx != NULL && ogInst->ctx != this) {
      return ogInst->ctx->pick_scene_id();
    }
  }
  return id.i;
}
#endif

void
game_object::reg_entity(data::component* entity, const bool regent)
{
  if (entity != NULL) {
    // ASSERT(!regent || (regent && entity->ctx == NULL));
    if (regent && entity->ctx == NULL) {
      entity->set_ctx(this);
    }
  }
}

void
game_object::on_collision(const geom::collision_result& collres)
{
  mSAFE_CALL_COMPONENT(m_controller, m_controller->on_collision(collres););
}

// tree node virtual methods override
void
game_object::on_post_elem_added(bool update)
{

  // Send messages to objects near obj in the hierarchy, that the obj is changed
  if (object_type != OBJTYPE_ANIM_MOVING) {
    set_is_updated(true, true);
  }
  if (id.graph != NULL) {
    id.graph->on_post_object_added(this, update);
  }
}
void
game_object::on_post_elem_changed()
{

  // Send messages to objects near obj in the hierarchy, that the obj is changed
  if (object_type != OBJTYPE_ANIM_MOVING) {
    set_is_updated(true, true);
  }
  if (id.graph != NULL) {
    id.graph->on_post_object_changed(this);
  }
}
void
game_object::on_pre_elem_removed()
{
  if (id.graph != NULL) {
    id.graph->on_pre_object_removed(this);
  }
}

structs::list<graphs::edge*>&
data::game_object::graph_edges()
{
  return mc_edges_list;
}

void
game_object::init(bool recurse)
{
  mSAFE_CALL_COMPONENT(m_controller, m_controller->init(););
  mSAFE_CALL_COMPONENT(m_og_instance, m_og_instance->init());

  mSAFE_CALL_COMPONENT(m_transform, m_transform->init());
  mSAFE_CALL_COMPONENT(m_drawable_instance, m_drawable_instance->init());
  mSAFE_CALL_COMPONENT(m_collider, m_collider->init());
  mSAFE_CALL_COMPONENT(m_camera_ctl, m_camera_ctl->init());
  mSAFE_CALL_COMPONENT(m_spline_ctl, m_spline_ctl->init());
  mSAFE_CALL_COMPONENT(m_controller, m_controller->init());
  mSAFE_CALL_COMPONENT(m_animator, m_animator->init());
  mSAFE_CALL_COMPONENT(m_trail_renderer, m_trail_renderer->init());
  mSAFE_CALL_COMPONENT(m_particle_emitter, m_particle_emitter->init());

  mSAFE_CALL_COMPONENT(m_light_ctl, m_light_ctl->init());
  mSAFE_CALL_COMPONENT(m_trigger, m_trigger->init());
  mSAFE_CALL_COMPONENT(m_decal_spawner, m_decal_spawner->init());
  mSAFE_CALL_COMPONENT(m_sound_ctl, m_sound_ctl->init());
  mSAFE_CALL_COMPONENT(m_sound_listener, m_sound_listener->init());

  if (!recurse) {
    return;
  }
  for (int chi = 0; chi < child_objects().size(); chi++) {
    data::game_object* obj_ = child_objects()[chi];
    if (obj_ != NULL) {
      ((data::game_object*)obj_)->init();
    }
  }
}
void
game_object::uninit(bool recurse)
{
  if (!recurse) {
    return;
  }
  for (int chi = 0; chi < child_objects().size(); chi++) {
    data::game_object* obj_ = child_objects()[chi];
    if (obj_ != NULL) {
      ((data::game_object*)obj_)->uninit();
    }
  }
}

data::game_object*
game_object::closest_root()
{
  if (id.graph != NULL) {
    return id.graph->root_object();
  } else if (&m_scene_node != NULL) {
    if (m_scene_node->get_active_scene() != NULL) {
      return m_scene_node->get_active_scene()->root_object();
    }
    return ::scene::scene::active_scene->root_object();
  }
  return NULL;
}

void
game_object::set_is_updated(bool notifyChildren,
                             bool notifyParents,
                             data::game_object* parentToStopAt,
                             int notifyDepth)
{
  skip_update_call = false;
  if (notifyDepth > 256) {
    return;
  }
  if (notifyChildren) {
    const bool instanceSubgraphNode =
      (id.graph != NULL && id.graph->root_object() != this);
    if (!instanceSubgraphNode) {
      for (int chi = 0; chi < child_objects().size(); chi++) {
        data::game_object* obj = child_objects()[chi];
        if (obj == NULL || obj == this) {
          continue;
        }
        if (m_og_instance.ref() != NULL &&
            obj->id.graph == (data::objects_graph*)m_og_instance.ref()) {
          continue;
        }
        obj->set_is_updated(notifyChildren, false, NULL, notifyDepth + 1);
      }
    }
  }
  if (notifyParents) {
    if (this == parentToStopAt) {
      return;
    }
    data::game_object* parentObjRef = parent();
    if (parentObjRef != NULL && parentObjRef != this) {
      parentObjRef->set_is_updated(
        false,
        notifyParents,
        parentToStopAt != NULL ? parentToStopAt : this,
        notifyDepth + 1);
    }
  }
}

bool
game_object::is_true_child_obj(_size chi)
{
  const data::game_object* chiobj = m_child_objects[chi];
  if (chiobj == NULL ||
      (m_og_instance.ref() != NULL &&
       chiobj->id.graph == m_og_instance.ref())) {
    return false;
  }
  return true;
}

void
game_object::unmap_child(game_object* child)
{
  if (child->m_name.getLength() == 0) {
    return;
  }
  game_object** mapped = m_child_objects_map[child->m_name];
  if (mapped != NULL && *mapped == child) {
    m_child_objects_map.remove(child->m_name);
  }
}

void
game_object::soft_delete_object(bool recurse,
                                game_object* surrogate,
                                bool silent)
{
  skip_update_call = false;
  soft_delete(silent); // The crash is related to object links.
  change_parent(surrogate, !silent);
  if (!recurse) {
    return;
  }
  for (_size chi = m_child_objects.size(); chi > 0;) {
    chi--;
    game_object* gobj_ = m_child_objects[chi];

    if (!is_true_child_obj(chi)) {
      continue;
    }
    gobj_->soft_delete_object(recurse, surrogate, silent);
  }
}

void
game_object::set_delete_on_frame_end(bool dodelete)
{
  if (id.graph == NULL) {
    return;
  }

  // TODO: maybe optmize this abit - the object to remember its position in
  // this array, and not to seach for it every time
  structs::list<data::game_object*>::itt itt =
    id.graph->delete_obj_queue.find(this);
  if (dodelete && itt == id.graph->delete_obj_queue.end()) {
    id.graph->delete_obj_queue.push_back(this);
    return;
  }
  if (!dodelete && itt != id.graph->delete_obj_queue.end()) {
    id.graph->delete_obj_queue.remove(itt);
  }
}

bool
game_object::is_dead_on_frame_end()
{
  if (id.graph == NULL) {
    return false;
  }
  return id.graph->delete_obj_queue.find(this) !=
         id.graph->delete_obj_queue.end();
}

void
game_object::change_parent(game_object* newparnt, bool update)
{
  change_parent(newparnt != NULL ? newparnt->id : NULL_GOID, update);
}

void
game_object::change_parent(const g_object_id& newparnt, bool update)
{
  if (newparnt == m_parent_id) {
    return;
  }
  game_object* before = parent();
  if (before != NULL) {
    on_pre_elem_removed();
    before->unmap_child(this);
    before->m_child_objects.remove(before->m_child_objects.find(this));
  }
  m_parent_id = newparnt;
  game_object* now = parent();
  if (now != NULL) {
    now->m_child_objects.push_back(this);
    if (m_name.getLength() > 0) {
      now->m_child_objects_map.set(m_name, this);
    }
    on_post_elem_added(update);
  }
}

void
game_object::set_name(const structs::string& newname)
{
  if (newname == m_name) {
    return;
  }
  game_object* parentObj = parent();
  if (parentObj != NULL) {
    parentObj->unmap_child(this);
  }
  m_name = newname;
  if (parentObj != NULL) {
    if (m_name.getLength() > 0) {
      parentObj->m_child_objects_map.set(m_name, this);
    }
    on_post_elem_changed();
  }
}

void
game_object::on_lifestate_set(bool silent)
{
  const bool alive = is_alive();

  if (m_drawable_instance.ref() != NULL) {
    if (alive) {
      m_drawable_instance->show();
    }
    // The culling writes the visible flag of a drawable without moving it in
    // its drawlist: this moves it in any case.
    m_drawable_instance->set_visibility_fast(alive);
  }
  if (m_collider.ref() != NULL) {
    if (alive) {
      m_collider->activate();
    } else {
      m_collider->deactivate();
    }
  }
  transform()->m_is_updated = true;
  set_object_body_active(this, alive);

  for (int i = 0; i < m_links.size(); ++i) {
    m_links[i]->set_alive(alive, silent);
  }

  if (!silent) {
    if (m_og_instance.ref() != NULL) {
      m_og_instance->on_ctx_live_state_switch(alive);
    }
    on_post_elem_changed();
  }
}

// TODO: this method should have a different interface
void
game_object::remove_child_node(const structs::string& key,
                               game_object* surrogate)
{
  game_object** nod__ = m_child_objects_map[key];
  if (nod__ == NULL) {
    return;
  }
  (*nod__)->change_parent(surrogate);
}

void
game_object::clear_children(game_object* surrogate)
{
  for (_size chi = m_child_objects.size(); chi > 0;) {
    chi--;
    game_object* nod__ = m_child_objects[chi];

    if (!is_true_child_obj(chi)) {
      continue;
    }

    ASSERT(nod__ != NULL);
    nod__->change_parent(surrogate);
  }
  // We can't cal the methods below, because of the sub nodes of graph instances.
  // m_child_objects.clear();
  // m_child_objects_map.clear();
}

sp<geom::transform>&
game_object::transform()
{
  if (m_transform.ref() == NULL) {
    set(new geom::transform());
  }
  return m_transform;
}

// links

void
game_object::add_object_link(data::object_link& link)
{
  if (m_links.find(&link) == m_links.end()) {
    m_links.push_back(&link);
  }
  on_post_link_added(link);
}
void
game_object::remove_object_link(data::object_link& link, bool hard)
{
  structs::list<data::object_link*>::itt linkItt = m_links.find(&link);
  if (linkItt != m_links.end()) {
    on_pre_link_removed(link);
    if (hard) {
      m_links.remove(linkItt);
    }
  }
}

void
game_object::update_link_lists()
{
  mc_edges_list.clear();
  for (int i = 0; i < m_links.size(); ++i) {
    ASSERT(m_links[i] != NULL);
    if (m_links[i]->is_alive()) {
      mc_edges_list.push_back(m_links[i]);
    }
  }
}

void
game_object::on_post_link_added(data::object_link& link)
{
  update_link_lists();
}
void
game_object::on_pre_link_removed(data::object_link& link)
{
  update_link_lists();
}

object_query_results_list game_object::query_objects(const structs::string& fullName, _size maxNumItems) {
    
  //queries can be combined with &
  structs::list<structs::string> queries = structs::explode(fullName, '&');
  object_query_results_list results;
  for(int i=0; i< queries.size(); i++){
    structs::list<structs::string> queryParts = structs::explode(queries[i].trim(), '/');
    query_objects_recursive(queryParts, results,  0, false, maxNumItems);
  }
  return results;
}

void game_object::query_objects_recursive(const structs::list<structs::string>& queryParts, object_query_results_list& results, int currentIndex, bool dotsOn, _size maxNumItems) {

  if (currentIndex >= queryParts.size() || (maxNumItems > 0 && results.size()>= maxNumItems)) {
    return;
  }

  structs::string trimmedQueryPart= queryParts[currentIndex]; 

  //* - with all children
  //... - at any depth from this point, could be the current element, or children

  //bool condMatchAll= names[currentIndex] == "*";
  bool condMatchDots= trimmedQueryPart == "...";

  //Incorrect expression! Cannot have ".../..."
  ASSERT(!dotsOn || !condMatchDots);
  if(dotsOn && condMatchDots) {
    return;
  }

  bool dotsOnCurrent= dotsOn;
  if(condMatchDots) {
    // Incorrect expression! Cannot have "..." at the end.
    ASSERT(currentIndex < queryParts.size() - 1);
    if(currentIndex >= queryParts.size() - 1) {
      return;
    }
    currentIndex++;// Index gets updated!
    dotsOnCurrent= true;
  }

  // Scan first non "..." element.
  bool condNameMatch= m_name == trimmedQueryPart;
  const bool condMatchAll= trimmedQueryPart == "*";

  // Early exit for non-matches
  /*if(!condMatchAll && (!condNameMatch && !dotsOnCurrent)) {
    return;
  }*/

  // Incorrect expression! Cannot have ".../*" at the end.
  ASSERT(!dotsOnCurrent || !condMatchAll);
  if(dotsOnCurrent && condMatchAll) {
    return;
  }

  // Scan, until you find a match.
  if(dotsOnCurrent && !condNameMatch) {
    for (int i = 0; i < child_objects().size(); ++i) {
      child_objects()[i]->query_objects_recursive(queryParts, results, currentIndex, dotsOnCurrent, maxNumItems);
    }
    return;
  }

  dotsOnCurrent = false; //Dots are false from this point on.

  // No match for this branch.
  if (!condNameMatch && !condMatchAll) {
    return;
  }

  const bool condLastIndex= currentIndex == queryParts.size() - 1;

  // Matching logic.
  if(condLastIndex) {
    object_query_result result= object_query_result(id);
    result.query_type = object_query_type::OBJQUERY_OBJONLY;
    result.is_successful = true;
    results.push_back(object_query_result(id));
    return;
  }
  
  // We are not at the last index.

  //Handle armature node query
  if (queryParts.size()> currentIndex + 1 && queryParts[currentIndex + 1] == "armature") {
    object_query_result result;
    result.object_id = id;
    result.object_ptr = this;
    result.query_type = object_query_type::OBJQUERY_ARMATURE;
    result.is_successful = false;

    ::scene::visual::mesh_instance* meshInst= mDYN_CAST(::scene::visual::mesh_instance*, drawable_inst().ref());
    if(meshInst != NULL) {
      ::scene::armature_ctl_instance* armature_ctl_inst = meshInst->armature_ctl_instance.ref();
      if (armature_ctl_inst != NULL) {
        result.is_successful = true;//We have an armature.
        result.armature_instance_ptr= armature_ctl_inst; 
        result.armature_ptr = armature_ctl_inst->armature_ctl;//Reached this point.
        if (currentIndex + 2 < queryParts.size()) {
          result.query_type = object_query_type::OBJQUERY_ARMATURE_JOINT;
          const structs::string jointName = queryParts[currentIndex + 2];
          result.armature_joint_index = result.armature_ptr->find_joint_index_by_id(jointName);
          result.is_successful = (result.armature_joint_index != cNPOS32);
        }
      }
    }
    results.push_back(result);
    return;
  }

  //Query continues to child objects.
  for (int i = 0; i < child_objects().size(); ++i) {

    //Early exit, if enough objects are found.
    if((maxNumItems > 0 && results.size()>= maxNumItems)){
      break;
    }
    child_objects()[i]->query_objects_recursive(queryParts, results, currentIndex + 1, dotsOnCurrent, maxNumItems);
  }
  
}

#undef mSAFE_CALL_COMPONENT

} // namespace data