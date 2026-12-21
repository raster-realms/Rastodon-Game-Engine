#include "./og_instance.h"

#include "../../../conf.h"
#include "../../../game/game.h"
#include "../../../geom/transform.h"
#include "../../../macros.h"
#include "../../../settings.h"
#include "../object_physics.h"

#include "../../../scene/scene.h"
#include "../../../scene/scenenode.h"
#include "../../../geom/nav/nav_mesh.h"
#include "../../../geom/spline/path_follower.h"
#include "../../../geom/spline/spline_ctl.h"
#include "../../../scene/lights/lightctl.h"
#include "../../../scene/visual/debug/functions.h"
#include "../../../scene/visual/effects/trail_renderer.h"
#include "../../../scene/visual/effects/decal_spawner.h"
#include "../../../scene/visual/effects/gi_probe_grid.h"


// clang-format off
#define CALL_ON_CTX_OBJ_GRAPH(aa, func)                                       \
  if ((aa)->scene_node().ref() != NULL &&                                     \
      (aa)->scene_node()->get_active_scene() != NULL)                         \
  { (aa)->scene_node()->get_active_scene()->func }                            \
  else if (::scene::scene::active_scene != NULL)                                \
  { ::scene::scene::active_scene->func }

// clang-format on

namespace {

void
show_instance_drawable(data::game_object* obj)
{
  if (obj == NULL) {
    return;
  }
  ::scene::visual::drawable_instance* drawable = obj->drawable_inst().ref();
  if (drawable == NULL) {
    return;
  }
  drawable->ctx = obj;
  if (obj->is_alive()) {
    drawable->set_visibility_fast(true);
    drawable->update_basis();
  }
}

void
connect_instance_scene_bits(data::game_object* host, data::game_object* obj)
{
  if (host == NULL || obj == NULL) {
    return;
  }
  ::scene::scene* scn = NULL;
  if (host->scene_node().ref() != NULL) {
    scn = host->scene_node()->get_active_scene();
  }
  if (scn == NULL) {
    scn = ::scene::scene::active_scene;
  }
  if (scn == NULL) {
    return;
  }
  if (obj->scene_node().ref() == NULL) {
    obj->set(new ::scene::scene_node(scn), true, true);
  } else {
    obj->scene_node()->set_active_scene(scn);
  }
  scn->connect_light_ctl(obj);
  ::scene::light_ctl* lctl = obj->light_ctl().ref();
  if (lctl != NULL && lctl->ctx != obj) {
    lctl->set_ctx(obj);
  }
  scn->connect_probe_grid_ctl(obj);
}

void
recompute_object_transform_chain(data::game_object* obj)
{
  if (obj == NULL) {
    return;
  }

  structs::list<data::game_object*> chain;
  data::game_object* cur = obj;
  while (cur != NULL) {
    chain.push_back(cur);
    cur = cur->parent();
  }

  for (int i = chain.size() - 1; i >= 0; --i) {
    geom::transform* tr = chain[i]->transform().ref();
    if (tr != NULL) {
      tr->m_is_updated = true;
      tr->recompute_transform(false);
    }
  }
}

void
refresh_instance_object_components(data::game_object* obj, bool& enableGi)
{
  if (obj == NULL) {
    return;
  }

  ::scene::light_ctl* lctl = obj->light_ctl().ref();
  if (lctl != NULL) {
    lctl->ensure_scene_connected();
    lctl->sync_projector_camera();
  }

  geom::spline::spline_ctl* sctl = obj->spline().ref();
  if (sctl != NULL) {
    if (sctl->ctx != obj) {
      sctl->set_ctx(obj);
    }
    sctl->sync_transform();
    sctl->rebuild();
  }

  ::scene::visual::effects::trail_renderer* trail = obj->trail_renderer().ref();
  if (trail != NULL) {
    if (trail->ctx != obj) {
      trail->set_ctx(obj);
    }
    trail->uninit();
    trail->init();
  }

  ::scene::visual::effects::decal_spawner* spawner = obj->decal_spawner().ref();
  if (spawner != NULL) {
    if (spawner->ctx != obj) {
      spawner->set_ctx(obj);
    }
    spawner->uninit();
    spawner->init();
  }

  ::scene::visual::effects::gi_probe_grid_ctl* grid = obj->gi_probe_grid().ref();
  if (grid != NULL) {
    if (grid->ctx != obj) {
      grid->set_ctx(obj);
    }
    grid->init();
    grid->load_baked_file();
    grid->paused_update();
    enableGi = true;
  }
}

void
apply_definition_drawinst(data::game_object* obj,
                          const data::json::object* drawJson)
{
  if (obj == NULL || drawJson == NULL || drawJson->size() == 0) {
    return;
  }

  ::scene::visual::drawable_instance* existing = obj->drawable_inst().ref();
  if (existing != NULL) {
    ::scene::visual::drawlist* existingList = existing->drawlist->ref;
    if (existingList != NULL) {
      existingList->remove_instance(existing);
    }
    obj->unset(data::component_type::COMP_DRAWABLE_INST);
  }

  obj->apply_drawinst_json(const_cast<data::json::object*>(drawJson));
}

static math::basis
authored_transform_basis(data::game_object* obj)
{
  math::basis basis;
  basis.identity();
  if (obj == NULL || obj->transform().ref() == NULL) {
    return basis;
  }
  return obj->transform()->local();
}

static math::basis
definition_object_world(const data::objects_graph* graph, int objectIndex)
{
  math::basis identity;
  identity.identity();
  if (graph == NULL || objectIndex < 0 ||
      objectIndex >= graph->objects().size()) {
    return identity;
  }

  data::game_object* obj = graph->objects()[objectIndex];
  if (obj == NULL) {
    return identity;
  }

  math::basis localBasis = authored_transform_basis(obj);
  data::g_object_id parentId = obj->parent_id();
  if (parentId.i == cNPOS || parentId.graph != graph) {
    return localBasis;
  }

  const int parentIndex = (int)parentId.i;
  if (parentIndex < 0 || parentIndex >= graph->objects().size() ||
      parentIndex == objectIndex) {
    return localBasis;
  }

  return definition_object_world(graph, parentIndex) * localBasis;
}

static math::basis
og_coordinate_root(const data::objects_graph* /*source*/)
{
  math::basis root;
  root.identity();
  return root;
}

static math::basis
instance_local_from_definition(const data::objects_graph* source,
                               int defIndex,
                               int defParentIndex,
                               bool parentIsHost)
{
  const math::basis absWorld = definition_object_world(source, defIndex);
  if (defParentIndex >= 0 && !parentIsHost) {
    const math::basis parentAbs =
      definition_object_world(source, defParentIndex);
    return parentAbs.inverse() * absWorld;
  }
  return og_coordinate_root(source).inverse() * absWorld;
}

void
resolve_instance_parents(data::og_instance* inst,
                         const data::objects_graph* source,
                         data::game_object* host,
                         const math::vec3& savedPos,
                         const math::quat& savedRot,
                         const math::mat3& savedScale,
                         bool haveHostPose)
{
  if (inst == NULL || source == NULL || host == NULL) {
    return;
  }

  const structs::list<data::game_object*>& instObjs = inst->objects();
  const int defCount = source->objects().size();
  const int expectedCount = defCount + 1;
  if (defCount <= 0 || instObjs.size() < expectedCount) {
    return;
  }

  OBJECTS_DO_SILENT({
    if (haveHostPose && host->transform().ref() != NULL) {
      host->transform()->pos.set(savedPos);
      host->transform()->rot.set(savedRot);
      host->transform()->scale.set(savedScale);
    }

    for (int defi = 0; defi < defCount; ++defi) {
      const int instChi = defi + 1;
      data::game_object* newObj = instObjs[instChi];
      data::game_object* sourceObj = source->objects()[defi];
      if (newObj == NULL || sourceObj == NULL) {
        continue;
      }

      data::g_object_id parentId = sourceObj->parent_id();
      int defParentIndex = -1;
      if (parentId.i != cNPOS && parentId.i < (_size)source->objects().size() &&
          (int)parentId.i != defi) {
        defParentIndex = (int)parentId.i;
      }

      data::game_object* parentObj = NULL;
      int instParentIndex = 0;
      if (defParentIndex >= 0) {
        instParentIndex = defParentIndex + 1;
        if (instParentIndex >= 0 && instParentIndex < instObjs.size()) {
          parentObj = instObjs[instParentIndex];
        }
      }
      const bool parentIsHost = (parentObj == NULL);
      if (parentIsHost) {
        parentObj = host;
        instParentIndex = 0;
      }
      if (parentObj == NULL) {
        continue;
      }

      data::g_object_id parId;
      parId.i = (_size)instParentIndex;
      parId.graph = (data::objects_graph*)inst;
      parId.gtype = data::g_type::GTYPE_OBJECT;
      newObj->change_parent(parId);
      geom::transform* newTr = newObj->transform().ref();
      if (newTr == NULL) {
        continue;
      }

      newTr->m_use_parent_rot = true;
      newTr->m_use_parent_scale = true;
      newTr->set_local(instance_local_from_definition(
        source, defi, defParentIndex, parentIsHost));
      newTr->m_is_updated = true;
    }

    if (host->transform().ref() != NULL) {
      host->transform()->m_is_updated = true;
      host->transform()->recompute_transform(true);
    }
  });
}

} // namespace

namespace data {

og_instance::og_instance(og_definition* def, data::game_object* rootObj)
  : data::objects_graph(rootObj)
  , data::component((uint32)data::component_type::COMP_OG_INST)
  , version(0)
  , definition(def)
  , m_instance_collider(NULL)
  , m_instance_container_tree(NULL)
  , m_collider_constructed(false)
  , m_definition_mtime(0)
{
  if (def != NULL) {
    og_path = def->storage_path;
  }
}

og_instance::og_instance(const og_instance& oth)
  : data::objects_graph(NULL)
  , data::component((uint32)data::component_type::COMP_OG_INST)
  , version(0)
  , definition(oth.definition)
  , og_path(oth.og_path)
  , m_instance_collider(NULL)
  , m_instance_container_tree(NULL)
  , m_collider_constructed(false)
  , m_definition_mtime(oth.m_definition_mtime)
{
  ASSERT(definition != NULL);
}

og_instance::~og_instance()
{
  if (before_objects_deleted != NULL) {
    before_objects_deleted(this);
  }
  drop_prepared_objects();
  m_collider_constructed = false;
  m_instance_collider = NULL;
  if (m_instance_container_tree != NULL) {
    m_instance_container_tree->clear();
    bool ownedByObject = false;
    for (int i = 0; i < m_objects.size(); ++i) {
      data::game_object* obj = m_objects[i];
      if (obj != NULL && obj->collider().ref() == m_instance_container_tree) {
        ownedByObject = true;
        break;
      }
    }
    if (!ownedByObject) {
      mSAFE_DELETE(m_instance_container_tree);
    } else {
      m_instance_container_tree = NULL;
    }
  }
}

structs::string
og_instance::get_id()
{
  return ctx->name();
}

void (*og_instance::before_objects_deleted)(og_instance* inst) = NULL;

void
og_instance::drop_objects()
{
  if (before_objects_deleted != NULL) {
    before_objects_deleted(this);
  }
  // the links first: they tell the objects at their ends
  clear_object_links();
  clear_game_objects();
}

void
og_instance::clear_subgraph()
{
  drop_objects();
  mSAFE_DELETE(m_instance_container_tree);
  m_instance_collider = NULL;
  m_collider_constructed = false;
}

void
og_instance::sync_instance_transforms()
{
  if (ctx == NULL || m_objects.size() == 0) {
    return;
  }

  for (int i = 0; i < m_objects.size(); ++i) {
    data::game_object* obj = m_objects[i];
    if (obj == NULL || !obj->is_alive()) {
      continue;
    }

    recompute_object_transform_chain(obj);

    ::scene::visual::drawable_instance* drawable = obj->drawable_inst().ref();
    if (drawable != NULL) {
      drawable->ctx = obj;
      drawable->update_basis();
    }

    ::scene::light_ctl* lctl = obj->light_ctl().ref();
    if (lctl != NULL) {
      lctl->sync_projector_camera();
    }
  }
}

void
og_instance::sync_instance_visuals(bool recomputeFromRoot)
{
  if (ctx == NULL || m_objects.size() == 0) {
    return;
  }

  bool enableGi = false;
  for (int i = 0; i < m_objects.size(); ++i) {
    data::game_object* obj = m_objects[i];
    if (obj == NULL || !obj->is_alive()) {
      continue;
    }

    recompute_object_transform_chain(obj);

    ::scene::visual::drawable_instance* drawable = obj->drawable_inst().ref();
    if (drawable != NULL) {
      drawable->ctx = obj;
      CALL_ON_CTX_OBJ_GRAPH(ctx, connect_drawable_inst(drawable);)
    }
    show_instance_drawable(obj);
    connect_instance_scene_bits(ctx, obj);
    refresh_instance_object_components(obj, enableGi);
  }

  if (enableGi && global_settings != NULL) {
    global_settings->rendering.do_gi_probes = true;
    global_settings->rendering.do_SSAO = true;
  }
}

bool
og_instance::regenerate()
{
  ASSERT(ctx != NULL);
  if (ctx == NULL || og_path.getLength() == 0) {
    return false;
  }

  definition = og_definition::get_or_load(og_path);
  if (definition == NULL) {
    return false;
  }
  if (m_objects.size() > 0 && m_root_object != NULL &&
      m_definition_mtime == definition->file_mtime &&
      version >= definition->version &&
      m_objects.size() == definition->objects().size() + 1) {
    return false;
  }

  copy_definition_data();
  version = definition->version;
  m_definition_mtime = definition->file_mtime;
  ctx->on_post_elem_changed();
  return true;
}

void
og_instance::duplicate_from(const og_instance& source)
{
  if (ctx == NULL || source.ctx == NULL || source.m_objects.size() == 0) {
    return;
  }

  drop_objects();

  mSAFE_DELETE(m_instance_container_tree);
  m_instance_collider = NULL;
  m_collider_constructed = false;

  definition = source.definition;
  og_path = source.og_path;
  version = source.version;

  OBJECTS_DO_SILENT({
    for (int chi = 0; chi < source.m_objects.size(); ++chi) {
      if (chi == 0) {
        m_root_object = ctx;
        m_objects.push_back(m_root_object);
      } else {
        data::game_object* srcObj = source.m_objects[chi];
        data::game_object* clonedObj = srcObj->clone();
        clonedObj->id = srcObj->id;
        clonedObj->id.graph = (data::objects_graph*)this;
        m_objects.push_back(clonedObj);
        clonedObj->set_alive(srcObj->is_alive());
        on_post_object_added(clonedObj);
      }
    }

    for (int chi = 1; chi < m_objects.size(); ++chi) {
      data::game_object* newObj = m_objects[chi];
      data::g_object_id parentId = source.m_objects[chi]->parent_id();
      int parentIndex = 0;
      if (parentId.i != cNPOS && parentId.i < (_size)m_objects.size()) {
        parentIndex = (int)parentId.i;
      }
      data::game_object* parentObj = m_objects[parentIndex];
      if (parentObj == NULL) {
        continue;
      }
      data::g_object_id parId;
      parId.i = (_size)parentIndex;
      parId.graph = (data::objects_graph*)this;
      parId.gtype = data::g_type::GTYPE_OBJECT;
      newObj->change_parent(parId);
    }
  });

  copy_instance_links_from(&source);
  take_follower_paths(0);

  if (m_instance_collider != NULL) {
    m_collider_constructed = true;
    CALL_ON_CTX_OBJ_GRAPH(ctx, connect_collider(m_instance_collider);)
  }

  sync_instance_visuals(true);
  finish_nested_instances();
  if (definition != NULL) {
    m_definition_mtime = definition->file_mtime;
  }
}

data::game_object*
og_instance::new_object_from(const og_definition* def, int index)
{
  data::game_object* obj = NULL;
  OBJECTS_DO_SILENT({
    obj = def->objects()[index]->clone();
    // the copy names the definition as its graph
    obj->id = NULL_GOID;
    apply_definition_drawinst(obj, def->drawinst_for(index));
    // (an og it nests is switched off when it is there, see
    // finish_nested_instances)
    if (def->component_disabled(index, "drawable") &&
        obj->drawable_inst().ref() != NULL) {
      obj->drawable_inst()->set_hidden(true);
    }
  });
  return obj;
}

void
og_instance::take_prepared_objects(structs::list<data::game_object*>& objs)
{
  drop_prepared_objects();
  m_prepared_objects = objs;
  objs.clear();
}

void
og_instance::drop_prepared_objects()
{
  for (int i = 0; i < (int)m_prepared_objects.size(); ++i) {
    delete m_prepared_objects[i];
  }
  m_prepared_objects.clear();
}

void
og_instance::copy_definition_data()
{
  if (definition == NULL ||
      m_prepared_objects.size() != definition->objects().size()) {
    drop_prepared_objects();
  }
  drop_objects();

  mSAFE_DELETE(m_instance_container_tree);
  m_instance_collider = NULL;
  m_collider_constructed = false;

  if (ctx == NULL || definition == NULL || definition->objects().size() == 0) {
    return;
  }

  math::vec3 savedPos(0.0f, 0.0f, 0.0f);
  math::quat savedRot;
  math::mat3 savedScale;
  savedScale.identity();
  bool haveHostPose = false;
  if (ctx->transform().ref() != NULL) {
    savedPos = *ctx->transform()->pos;
    savedRot = *ctx->transform()->rot;
    savedScale = *ctx->transform()->scale;
    haveHostPose = true;
  }

  OBJECTS_DO_SILENT({
    m_root_object = ctx;
    m_objects.push_back(m_root_object);

    for (int defi = 0; defi < definition->objects().size(); ++defi) {
      data::game_object* clonedObj = m_prepared_objects.size() > 0
                                       ? m_prepared_objects[defi]
                                       : new_object_from(definition, defi);
      // the host is object 0 here, so the ids are not those of the definition
      clonedObj->id =
        data::g_object_id(m_objects.size(), (data::objects_graph*)this);
      m_objects.push_back(clonedObj);
      clonedObj->set_alive(true);
      on_post_object_added(clonedObj);
    }
  });
  m_prepared_objects.clear();

  resolve_instance_parents(
    this, definition, ctx, savedPos, savedRot, savedScale, haveHostPose);

  copy_instance_links_from(definition, 1);
  take_follower_paths(1);

  if (m_instance_collider != NULL) {
    m_collider_constructed = true;
    CALL_ON_CTX_OBJ_GRAPH(ctx, connect_collider(m_instance_collider);)
  }

  sync_instance_visuals(false);
  finish_nested_instances();
  if (definition != NULL) {
    m_definition_mtime = definition->file_mtime;
  }
}

// The followers are copies: their paths are still those of what was copied.
void
og_instance::take_follower_paths(int idOffset)
{
  for (int i = 1; i < m_objects.size(); ++i) {
    geom::spline::path_follower* follower =
      m_objects[i] != NULL ? m_objects[i]->path_follower().ref() : NULL;
    if (follower != NULL && follower->path_id.i != cNPOS) {
      follower->path_id.i += idOffset;
      follower->path_id.graph = (data::objects_graph*)this;
    }
  }
}

void
og_instance::finish_nested_instances()
{
  for (int i = 1; i < m_objects.size(); ++i) {
    data::game_object* obj = m_objects[i];
    if (obj == NULL) {
      continue;
    }
    if (obj->og_instance().ref() != NULL) {
      obj->og_instance()->try_finish_load();
    }
  }
  switch_off_disabled();
  create_bodies();
}

void
og_instance::create_bodies()
{
  for (int i = 1; definition != NULL && i < m_objects.size(); ++i) {
    const data::json::object* settings = definition->physics_for(i - 1);
    if (settings != NULL && m_objects[i] != NULL &&
        !definition->component_disabled(i - 1, "collider")) {
      create_object_body(m_objects[i], *settings);
    }
  }
}

void
og_instance::switch_off_disabled()
{
  if (definition == NULL) {
    return;
  }
  for (int i = 1; i < m_objects.size(); ++i) {
    data::game_object* obj = m_objects[i];
    if (obj == NULL) {
      continue;
    }
    if (obj->og_instance().ref() != NULL &&
        definition->component_disabled(i - 1, "og_instance")) {
      obj->og_instance()->on_ctx_live_state_switch(false);
    }
    if (obj->collider().ref() != NULL &&
        definition->component_disabled(i - 1, "collider")) {
      obj->collider()->deactivate();
    }
    if (obj->path_follower().ref() != NULL &&
        definition->component_disabled(i - 1, "path_follower")) {
      obj->path_follower()->set_active(false);
    }
    if (obj->nav_mesh().ref() != NULL &&
        definition->component_disabled(i - 1, "nav_mesh")) {
      obj->unset(component_type::COMP_NAV_MESH, true);
    }
  }
}

void
og_instance::update(const float dt)
{
  if (m_instance_collider != NULL && m_instance_collider->is_changed) {
    m_instance_collider->update(dt);
  }

  if (ctx == NULL || !ctx->is_alive()) {
    return;
  }

  for (int i = 0; i < m_objects.size(); ++i) {
    data::game_object* obj = m_objects[i];
    if (obj == NULL) {
      continue;
    }
    recompute_object_transform_chain(obj);
  }

  for (int i = 1; i < m_objects.size(); ++i) {
    data::game_object* obj = m_objects[i];
    if (obj != NULL && obj->is_alive()) {
      obj->update(dt, false);
    }
  }
}

void
og_instance::paused_update()
{
  if (m_instance_collider != NULL && m_instance_collider->is_changed) {
    m_instance_collider->update(0.0f);
  }

  if (ctx == NULL || !ctx->is_alive()) {
    return;
  }

  for (int i = 1; i < m_objects.size(); ++i) {
    data::game_object* obj = m_objects[i];
    if (obj != NULL && obj->is_alive()) {
      obj->paused_update(false);
    }
  }
}


void
og_instance::connect_collider(geom::collider* coll)
{
  if (coll == NULL) {
    return;
  }

  coll->is_active = true;
  coll->update_collider();

  if (m_instance_collider == NULL) {
    m_instance_collider = coll;
  } else {
    if (m_instance_container_tree == NULL) {
      m_instance_container_tree = new geom::container_tree();
      m_instance_container_tree->ctx = ctx;
      m_instance_container_tree->add(m_instance_collider, true);
    }
    m_instance_container_tree->add(coll, true);
    m_instance_collider = m_instance_container_tree;
  }
}

void
og_instance::on_post_object_added(game_object* obj)
{
  ASSERT(obj != NULL && ctx != NULL);

  geom::collider* colliderInst = obj->collider().ref();
  ASSERT(colliderInst == NULL || colliderInst->ctx == obj);
  connect_collider(colliderInst);

  ::scene::visual::drawable_instance* drawableInstance =
    obj->drawable_inst().ref();
  if (drawableInstance) {
    drawableInstance->ctx = obj;
    CALL_ON_CTX_OBJ_GRAPH(ctx, connect_drawable_inst(drawableInstance);)
    show_instance_drawable(obj);
  }
  connect_instance_scene_bits(ctx, obj);

  const bool skipNodeChanged = true;


  if (obj->object_type != game_object::OBJTYPE_ANIM_MOVING) {
    obj->set_is_updated(false, false);
  }
  data::objects_graph::on_post_object_added(obj);
}

void
og_instance::on_post_object_changed(game_object* obj)
{
  ASSERT(obj != NULL && ctx != NULL);

  geom::collider* colliderInst = obj->collider().ref();
  ASSERT(colliderInst == NULL || colliderInst->ctx == obj);
  connect_collider(colliderInst);

  ::scene::visual::drawable_instance* drawableInstance =
    obj->drawable_inst().ref();
  CALL_ON_CTX_OBJ_GRAPH(ctx, connect_drawable_inst(drawableInstance);)
  show_instance_drawable(obj);
  connect_instance_scene_bits(ctx, obj);

  if (obj == ctx) {
    sync_instance_transforms();
  }

  if (obj->object_type != game_object::OBJTYPE_ANIM_MOVING) {
    obj->set_is_updated(false, false);
  }
  data::objects_graph::on_post_object_changed(obj);
}

void
og_instance::to_json(data::json::object* changes_obj)
{
  ASSERT(og_path.getLength() > 0);
  structs::string relPath = og_path;
  if (global_settings != NULL) {
    // as og_definition::resolve_storage_path reads it
    const structs::string prefixes[2] = {global_settings->data_dir + "ogs/",
                                         global_settings->data_dir};
    for (int i = 0; i < 2; ++i) {
      const _size length = prefixes[i].getLength();
      if (length > 0 && relPath.getLength() > length &&
          platf::strncmp(relPath.cstr(), prefixes[i].cstr(), length) == 0) {
        relPath = relPath.substr(length);
        break;
      }
    }
  }
  (*changes_obj)["og"] = relPath;
  data::json::to_json(version, &(*changes_obj)["version"]);
}

void
og_instance::from_json(data::json::object* changes_obj)
{
  ASSERT(changes_obj != NULL);
  data::json::value& ogVal = (*changes_obj)["og"];
  ASSERT(ogVal.type() == data::json::value::TYPE_STRING);
  og_path = ogVal.unwrap<structs::string>();
  definition = og_definition::get_or_load(og_path);
  data::json::value* versionVal = &(*changes_obj)["version"];
  if (versionVal->type() != data::json::value::TYPE_NIL) {
    const bool parsed = data::json::parse(versionVal, &version);
    ASSERT(parsed);
    (void)parsed;
  }
}

void
og_instance::try_finish_load()
{
  if (ctx == NULL) {
    return;
  }
  if (definition == NULL && og_path.getLength() > 0) {
    definition = og_definition::get_or_load(og_path);
  }
  if (definition == NULL || m_objects.size() > 0) {
    return;
  }
  copy_definition_data();
  version = definition->version;
  if (definition != NULL) {
    m_definition_mtime = definition->file_mtime;
  }
  if (ctx != NULL) {
    ctx->on_post_elem_changed();
  }
}

void
og_instance::on_ctx_live_state_switch(bool livestat)
{
  geom::collider* ogCollider = collider();
  if (ogCollider != NULL) {
    if (!livestat) {
      ogCollider->deactivate();
    } else {
      ogCollider->activate();
    }
  }

  for (int i = 1; i < m_objects.size(); ++i) {
    m_objects[i]->set_alive(livestat);
    if (livestat) {
      show_instance_drawable(m_objects[i]);
    }
  }
  if (livestat) {
    switch_off_disabled(); // (the above has switched on everything)
  }
}

} // namespace data

#undef CALL_ON_CTX_OBJ_GRAPH
