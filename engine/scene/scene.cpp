#include "./scene.h"
#include "../data/objects/object_physics.h"

#include <engine/rend/helpers.h>
#include <algorithm>
#include <unordered_map>
#include <vector>

#include "../geom/transform.h"
#include "../data/memstore/memstore.h"
#include "../game/game.h"
#include "../physics.h"
#include "../platf.h"
#include "../settings.h"
#include "../structs/sort.h"
#include "./visual/effects/effects.h"
#include "./visual/effects/gi_probe_grid.h"
#include "./lights/light_culling.h"
#include "./lights/lightctl.h"
#include "./visual/meshes/meshinstance.h"
#include "./visual/meshes/billboard.h"
#include "./visual/meshes/text_label.h"


#include "../data/bin/bin.h"
#include "../data/objects/og/og_instance.h"
#include "../geom/transform.h"

namespace scene {

// structs::hashmap<structs::string, ::scene::scene*> ::scene::scene::scenes=
// structs::hashmap<structs::string, ::scene::scene*>();
static data::objects_graph*
scene_as_objects_graph(scene* scene)
{
  return static_cast<data::objects_graph*>(
    static_cast<data::named_objects_graph*>(scene));
}

static bool
scene_owns_object(scene* scene, data::game_object* obj)
{
  return scene != NULL && obj != NULL &&
         obj->id.graph == scene_as_objects_graph(scene);
}

scene* scene::active_scene = NULL;

#ifdef ENV_MODE_DEBUG
bool g_gpu_pick_pass_active = false;
#endif

scene_event_hndl::scene_event_hndl(::scene::scene* sceneobj)
  : scene(sceneobj)
{
  ASSERT(sceneobj != NULL);
  if (sceneobj == NULL) {
    return;
  }
  if (scene->__receivers.find(this) != scene->__receivers.end()) {
    return;
  }
  scene->__receivers.push_back(this);
}

scene_event_hndl::~scene_event_hndl()
{
  ASSERT(scene != NULL);
  if (scene == NULL) {
    return;
  }
  // unregister as scene handler
  scene->__receivers.remove(scene->__receivers.find(this));
}

void
scene_event_hndl::on_event(::scene::scene_event_type type, void* args)
{
}
void
scene_event_hndl::on_pre_update()
{
}
void
scene_event_hndl::on_post_update()
{
}
void
scene_event_hndl::on_post_draw()
{
}

scene::scene()
  : platf::display_hndl()
  , data::named_objects_graph(
      new data::game_object(data::g_object_id(data::NULL_GOID.i, this),
                            data::game_object::game_obj_type::OBJTYPE_STATIC,
                            "__scene_root_node"),
      NULL_STR)
  , state(scene::STATE_NULL)
  //, objects(structs::stringmapap<::scene::scene_node*>(32))
  , drawlist_material_bindings(
      structs::binheap<structs::weighted<drawlist_binding>>(
        structs::binheap<structs::weighted<drawlist_binding>>::TYPE_MIN))
  , active_camera(NULL)
  , binref(NULL)
{
  // root_object()->set_alive(true, true);
}

scene::scene(const structs::string& scname)
  : platf::display_hndl()
  , data::named_objects_graph(
      new data::game_object(
        data::NULL_GOID,
        data::game_object::game_obj_type::OBJTYPE_ANIM_STATIC,
        "__scene_root_node"),
      scname)
  , state(scene::STATE_NULL)
  //, objects(structs::stringmapap<::scene::scene_node*>(32))
  , drawlist_material_bindings(
      structs::binheap<structs::weighted<drawlist_binding>>(
        structs::binheap<structs::weighted<drawlist_binding>>::TYPE_MIN))
  , active_camera(NULL)
  , binref(NULL)
{
  // root_object()->set_alive(true, true);
  // if (name != NULL_STR) { scenes.set(name, this); }
}

scene::~scene()
{
  clear(); /*scenes.remove(name);*/
}

void
scene::init()
{
  ASSERT(state == scene::STATE_NULL);

  if (display == NULL) {
    ASSERT(false);
    return;
  }

  // add a default camera
  if (cameras.size() < 5) {
    cameras.resize(5);
    for (int ci = 0; ci < cameras.size(); ci++) {
      ::scene::camera* newCam =
        new camera(math::vec3(10.0f, 10.0f, 10.0f),        // pos
                          90.0f,                                  // fov
                          (float)display->width() / (float)display->height(), // aspect
                          0.1f,                                   // znear
                          1000.0f                                 // zfar
        );
      // newCam->set_look_at(math::vec3(0, 0, 0));
      // newCam->set_pos(math::vec3(10, 10, 10));
      // newCam->aspect = (display->width() / display->height());
      // newCam->recompute_projection_mat4(newCam->aspect);
      cameras[ci] = newCam;
    }
  }
  active_camera = cameras[0];

  ::scene::light::init_meshes();

  last_viewportVec = math::vec2(display->width(), display->height());
  // begin physics simulation
  if (m_physics_world == NULL) {
    m_physics_world = new physics::world();
  }
  physics::begin();

  // collisionTree.empty();
  // init scene objects
  root_object()->init(true);

  ::scene::visual::effects::register_with_scene(this);

  state = scene::STATE_ACTIVE; // scene is ready
}

void
scene::update_scene_collision_trees(const float dt)
{
  // try updating the trees
  // static_collider_tree.flag_forceUpdate = false;
  if (true || !global_settings->game_paused) {
    if (static_collider_tree.is_changed) {
      static_collider_tree.update(dt); //- this call causes major lag, and it is
    }
  }
  // not supposed to be ran anyways
  animated_collider_tree.update(dt);
  dynamic_collider_tree.update(dt);

  for (int ci = 0; ci < frame_collision_test_queue.size(); ++ci) {
    static_collider_tree.intersects(frame_collision_test_queue[ci]);
  }
  frame_collision_test_queue.clear_size();
}

void
scene::compute_collisions(const float dt, const float t)
{
  update_scene_collision_trees(dt);
  dynamic_collider_tree.get_intersect_pairs();
}

void
scene::paused_update()
{
  ::scene::visual::effects::begin_particle_frame();
  root_object()->paused_update(true);
  ::scene::visual::effects::end_particle_frame();
}

void
scene::update(const float dt, const float t)
{
#ifdef ENV_HAS_PROFILING
  float timePrelogic = 0.0f;
  profiling::time_start(timePrelogic);
#endif

  for (auto ritt = __receivers.begin(); ritt != __receivers.end(); ritt++) {
    if ((*ritt) == NULL) {
      continue;
    }
    (*ritt)->on_pre_update();
  }

#ifdef ENV_HAS_PROFILING
  profiling::time_add(timePrelogic, profiling::DURATION_PRELOGIC);
#endif

  ::scene::visual::effects::begin_particle_frame();
  root_object()->update(dt, true);
  ::scene::visual::effects::end_particle_frame();
}

void
scene::set_subpixel_jitter(float jitterPxX, float jitterPxY)
{
  m_has_subpixel_jitter = true;
  m_subpixel_jitter_x = jitterPxX;
  m_subpixel_jitter_y = jitterPxY;
}

void
scene::clear_subpixel_jitter()
{
  m_has_subpixel_jitter = false;
  m_subpixel_jitter_x = 0.0f;
  m_subpixel_jitter_y = 0.0f;
}

// each material bound once, the materials by their priority, lowest first (those
// of the same priority where the first of their drawlists was)
void
scene::sort_draw_order()
{
  const auto& bindings = drawlist_material_bindings.flat_heap();
  if (!m_draw_order_old && m_draw_order.size() == bindings.size()) {
    return;
  }
  m_draw_order_old = false;
  std::unordered_map<const ::scene::visual::material*, size_t> place;
  std::vector<std::vector<drawlist_binding>> groups;
  for (_size i = 0; i < bindings.size(); ++i) {
    const drawlist_binding& bind = bindings[i].context;
    const ::scene::visual::material* mat = bind.first->get_drawlist_material(bind.second);
    const auto found = place.insert(std::make_pair(mat, groups.size()));
    if (found.second) {
      groups.push_back(std::vector<drawlist_binding>());
    }
    groups[found.first->second].push_back(bind);
  }
  // (the heap's array is only partly in order)
  std::vector<std::pair<double, size_t>> byPriority;
  byPriority.reserve(groups.size());
  for (const auto& entry : place) {
    byPriority.push_back(
      std::make_pair(entry.first != NULL ? (double)entry.first->priority : 0.0, entry.second));
  }
  std::stable_sort(byPriority.begin(), byPriority.end(),
                   [](const std::pair<double, size_t>& a, const std::pair<double, size_t>& b) {
                     return a.first < b.first || (a.first == b.first && a.second < b.second);
                   });
  m_draw_order.clear();
  for (const std::pair<double, size_t>& ordered : byPriority) {
    for (const drawlist_binding& bind : groups[ordered.second]) {
      m_draw_order.push_back(bind);
    }
  }
}

void
scene::find_seen_order(const ::scene::visual::view_volume& seen)
{
  structs::list<seen_binding>& run = m_seen_run;
  run.clear_size();
  m_seen_order.clear_size();
  // (the decals have a pass of their own, and the others are not in it)
  const bool decals = ::scene::visual::effects::effects_draw_filter() == ::scene::visual::effects::EFFECTS_DRAW_DECALS_ONLY;
  const ::scene::visual::material* last = NULL;
  for (_size i = 0; i <= m_draw_order.size(); ++i) {
    ::scene::visual::drawlist* list = i < m_draw_order.size() ? m_draw_order[i].first : NULL;
    const ::scene::visual::material* mat = list != NULL ? list->get_drawlist_material(m_draw_order[i].second) : NULL;
    if (list == NULL || mat != last) {
      structs::sort(run, m_seen_sort_room, [](const seen_binding& a, const seen_binding& b) { return a.nearest < b.nearest; });
      for (_size k = 0; k < run.size(); ++k) {
        m_seen_order.push_back(run[k].bind);
      }
      run.clear_size();
      last = mat;
    }
    float nearest = 0.0f;
    if (list != NULL && list->size_visible() > 0 &&
        ::scene::visual::effects::is_decal_drawable(list->drawable_type()) == decals && !list->is_out_of_view(seen, nearest)) {
      run.push_back({ nearest, m_draw_order[i] });
    }
  }
}

void
scene::begin_shadow_order()
{
  sort_draw_order();
  m_shadow_order.clear_size();
  for (_size i = 0; i < m_draw_order.size(); ++i) {
    if (::scene::drawlist_has_visible_shadow_casters(m_draw_order[i].first)) {
      m_shadow_order.push_back(m_draw_order[i]);
    }
  }
  m_shadow_order_used = true;
}

void
scene::end_shadow_order()
{
  m_shadow_order_used = false;
}

void
scene::draw(const float dt,
            const float t,
            const gl::shader_program::program_type rendertype,
            gl::uniform_data* extraUniforms)
{
  ASSERT(active_camera != NULL);

  const bool shadow_pass =
    rendertype == gl::shader_program::PROGRAM_SHADOWPASS;
  ::scene::visual::drawlist::reset_drawing();

  int curViewport[4] = { 0, 0, 0, 0 };
  rend::context()->get_viewport(curViewport);
  math::vec2 drawViewport((float)curViewport[2], (float)curViewport[3]);
  if (drawViewport.x < 1.0f || drawViewport.y < 1.0f) {
    drawViewport = last_viewportVec;
  }

  if (!active_camera->matrices_locked()) {
    active_camera->recompute_projection_mat4(active_camera->aspect);
  }
  last_projMatrix =
    active_camera
      ->get_projection_mat4(); // math::mat4();//active_camera->getProjection();
  if (m_has_subpixel_jitter && drawViewport.x >= 1.0f && drawViewport.y >= 1.0f) {
    const float jitterNdcX =
      (2.0f * m_subpixel_jitter_x) / drawViewport.x;
    const float jitterNdcY =
      (2.0f * m_subpixel_jitter_y) / drawViewport.y;
    if (last_projMatrix.e32 != 0.0f) {
      last_projMatrix.e02 += jitterNdcX * last_projMatrix.e32;
      last_projMatrix.e12 += jitterNdcY * last_projMatrix.e32;
    } else {
      last_projMatrix.e03 += jitterNdcX;
      last_projMatrix.e13 += jitterNdcY;
    }
  }
  last_viewMatrix =
    active_camera
      ->get_view_mat4(); // math::mat4();//active_camera->getViewMatrix();

  last_viewportVec = drawViewport;
  ::scene::visual::effects::prepare_billboard_draw();

  // loop through drawlist - material bindings and execute binding and draw

  sort_draw_order();
  const ::scene::visual::view_volume seen(last_viewMatrix, last_projMatrix);
  if (!shadow_pass) {
    find_seen_order(seen);
  }
  const auto& drawbindings_sorted__ = !shadow_pass ? m_seen_order : m_shadow_order_used ? m_shadow_order : m_draw_order;
  gl::shader_program* last_render_uniform_prog = NULL;
  for (auto matdrwlst_itt = drawbindings_sorted__.begin();
       matdrwlst_itt != drawbindings_sorted__.end();
       matdrwlst_itt++) {
    ::scene::visual::drawlist* drwlst_ = matdrwlst_itt->first;
    // const structs::string& name__ = drwlst_->drawable_type()->name;

    if (drwlst_->size_visible() == 0) {
      continue;
    }

    if (shadow_pass && !drawlist_has_visible_shadow_casters(drwlst_)) {
      continue;
    }

#ifdef ENV_MODE_DEBUG
    if (::scene::g_gpu_pick_pass_active &&
        ::scene::visual::effects::is_effects_drawable(
          drwlst_->drawable_type())) {
      continue;
    }
#endif

    const bool isDecal = ::scene::visual::effects::is_decal_drawable(
      drwlst_->drawable_type());
    if (shadow_pass && isDecal) {
      continue;
    }
    const int effectsFilter = ::scene::visual::effects::effects_draw_filter();
    if (isDecal) {
      if (effectsFilter != ::scene::visual::effects::EFFECTS_DRAW_DECALS_ONLY) {
        continue;
      }
    } else if (effectsFilter ==
               ::scene::visual::effects::EFFECTS_DRAW_DECALS_ONLY) {
      continue;
    }

    const _size locatmatid = matdrwlst_itt->second;

    gl::shader* shad = NULL;
    drwlst_->bind_material(
      rendertype,
      locatmatid,
      shad); // this function will internally reject re-binding the
             // material, if the material is the same
    if (shad == NULL || shad->active_program() == NULL) {
      continue;
    }
    gl::shader_program* active_prog = shad->active_program();
    if (active_prog != last_render_uniform_prog) {
      active_prog->bind_render_uniforms(&last_projMatrix,
                                        &last_viewMatrix,
                                        &drawViewport,
                                        &active_camera->pos());
      last_render_uniform_prog = active_prog;
      if (!shadow_pass) {
        active_prog->bind_clock();
      }
    }

#ifdef ENV_MODE_DEBUG
    if (!shadow_pass) {
      const _size pickPassLoc =
        shad->active_program()->get_uniform_locat("u_editor_pick_pass");
      if (pickPassLoc != cNPOS) {
        gl::shader::uniform1i(pickPassLoc,
                              ::scene::g_gpu_pick_pass_active ? 1 : 0);
      }
    }
#endif

    if (!shadow_pass && extraUniforms != NULL) {
      extraUniforms->set_shader(
        shad, false); // extra uniforms should have not cached indices
      extraUniforms->bind_uniforms();
    }

    drwlst_->draw(rendertype, locatmatid, shadow_pass ? NULL : &seen);
  }

  ::scene::visual::drawlist::reset_drawing();
}

void
scene::pre_update(const float dt, const float t)
{
  if (state != scene::STATE_ACTIVE) {
    return;
  }

  if (m_physics_world != NULL) {
    physics::pre_collisions(*m_physics_world);
  }

#ifdef ENV_HAS_PROFILING
  float timeCollisions = 0.0f;
  profiling::time_start(timeCollisions);
#endif

  // update collision trees
  compute_collisions(dt, t);

#ifdef ENV_HAS_PROFILING
  profiling::time_add(timeCollisions, profiling::DURATION_COLLISIONS);
  float timePhysics = 0.0f;
  profiling::time_start(timePhysics);
#endif

  // update physics
  if (m_physics_world != NULL) {
    data::bodies_from_objects(*m_physics_world, dt);
    physics::update(*m_physics_world, dt);
    data::objects_from_bodies(*m_physics_world);
  }

#ifdef ENV_HAS_PROFILING
  profiling::time_add(timePhysics, profiling::DURATION_PHYSICS);
#endif
}

void
scene::post_update(const float dt, const float t)
{
#ifdef ENV_HAS_PROFILING
  float timePostlogic = 0.0f;
  profiling::time_start(timePostlogic);
#endif

  for (auto ritt = __receivers.begin(); ritt != __receivers.end(); ritt++) {
    if ((*ritt) == NULL) {
      continue;
    }
    (*ritt)->on_post_update();
  }

#ifdef ENV_HAS_PROFILING
  profiling::time_add(timePostlogic, profiling::DURATION_POSTLOGIC);
#endif
}

void
scene::post_draw(const float dt, const float t)
{
#ifdef ENV_HAS_PROFILING
  profiling::time_start(
    profiling::momentary_values[profiling::DURATION_POSTDRAW]);
#endif

  for (auto ritt = __receivers.begin(); ritt != __receivers.end(); ritt++) {
    if ((*ritt) == NULL) {
      continue;
    }
    (*ritt)->on_post_draw();
  }

  // delete objects scheduled to be deleted
  process_deletion_queue();

#ifdef ENV_HAS_PROFILING
  profiling::time_end(
    profiling::momentary_values[profiling::DURATION_POSTDRAW]);
#endif
}

void
scene::uninit()
{
  if (state == STATE_DEACTIVATED)
    return;

  // uninit root scene node
  root_object()->uninit();

  // end physics simulation
  if (m_physics_world != NULL) {
    physics::end(*m_physics_world);
  }

  // scene is ready for disposal
  state = scene::STATE_DEACTIVATED;
}

void
scene::clear()
{
  visibility.clear();
  uninit(); // first uninit if necessary

  // destroy collisions data first
  dynamic_collider_tree.clear();
  static_collider_tree.clear();

  // destroy allocated cameras & objects
  for (int ci = 0; ci < cameras.size(); ci++) {
    mSAFE_DELETE(cameras[ci]);
  }
  cameras.clear();

  // destroy all object links
  clear_object_links();

  // destroy all objects (light_ctl components own scene lights)
  clear_game_objects();

  lights.clear();
  gi_probe_grids.clear();

  // destroy all drawlists
  clear_drawlists();

  mSAFE_DELETE(m_physics_world);

  // reseting the state ass well
  state = STATE_NULL;
}

// display handlers
void
scene::on_window_resize(const int winwidth, const int winheight)
{
  // last_viewportVec= math::vec2(1024, 1024);
  ASSERT(active_camera != NULL);
  float newAspect = ((float)winwidth / (float)winheight);
  /*TODO: Maybe recompute for all cameras.
    Otherwise, the projection matrix should be recomp. when the camera is
    changed.
  */
  active_camera->aspect = newAspect;
  active_camera->recompute_projection_mat4(newAspect);
  for (int i = 0; i < cameras.size(); ++i) {
    cameras[i]->aspect = newAspect;
    cameras[i]->recompute_projection_mat4(newAspect);
  }
}

void
scene::on_material_bind(::scene::visual::material* mat,
                        const gl::shader_program::program_type ptype)
{
}
void
scene::on_screen_draw(gl::shader* shader)
{
}

// drawable bindings
// TODO: extend try function results to special try function result enum with {
// FAILED, NEW, EXISTED}, or something like that
void
scene::use_drawable(::scene::visual::drawable* drwbl)
{
  for (drawable_binding& bind : drawable_bindings) {
    if (bind.first == drwbl) {
      bind.second++;
      return;
    }
  }
  drwbl->init();
  drawable_bindings.push_back(drawable_binding(drwbl, 1));
}

void
scene::release_drawable(::scene::visual::drawable* drwbl)
{
  for (_size bi = 0; bi < drawable_bindings.size(); ++bi) {
    drawable_binding& bind = drawable_bindings[bi];
    if (bind.first != drwbl) {
      continue;
    }
    if (--bind.second == 0) {
      drwbl->unbind();
      drwbl->uninit();
      drawable_bindings.removeAt(bi);
    }
    return;
  }
}

::scene::visual::drawlist*
scene::find_drawlist(::scene::visual::drawable* drwbl,
                     ::scene::visual::drawlist_ref::requirements* requirements)
{
  for (::scene::visual::drawlist* dl : drawlists) {
    if (dl->drawable_type() == drwbl &&
        (requirements == NULL ||
         requirements->mat_refs_list.has_equal_elements_with(
           dl->material_refs()))) {
      return dl;
    }
  }
  return NULL;
}

::scene::visual::drawlist*
scene::get_drawlist(::scene::visual::drawable* drwbl,
                    const _size max_inst_per_buff,
                    ::scene::visual::drawlist_ref::requirements* requirements)
{
  ASSERT(drwbl != NULL);
  if (drwbl == NULL) {
    return NULL;
  }
  ::scene::visual::drawlist* dl = find_drawlist(drwbl, requirements);
  if (dl != NULL) {
    return dl;
  }

  m_draw_order_old = true;
  dl = new ::scene::visual::drawlist(
    drwbl,
    this,
    max_inst_per_buff,
    (requirements != NULL) ? &requirements->mat_refs_list : NULL);
  drawlists.push_back(dl);
  use_drawable(drwbl); // before the materials: it readies the drawable

  // every part of the drawable is drawn, also with a shorter list of materials:
  // the last one is for the rest (get_drawlist_material)
  const ::scene::visual::material_refs_list& mats = dl->material_refs();
  const _size parts = drwbl->default_material_refs().size();
  for (_size mi = 0; mats.size() > 0 && mi < (parts > 0 ? parts : mats.size()); mi++) {
    ::scene::visual::material* mat = dl->get_drawlist_material(mi);
    ASSERT(mat != NULL);
    drawlist_material_bindings.insert(
      structs::weighted<drawlist_binding>(drawlist_binding(dl, mi),
                                          mat->priority));
  }
  return dl;
}

void
scene::remove_drawlist(::scene::visual::drawlist* dl)
{
  auto it = drawlists.find(dl);
  if (dl == NULL || it == drawlists.end()) {
    return;
  }
  drawlists.remove(it);
  m_draw_order_old = true;
  m_draw_order.clear(); // (it holds the list)

  const auto& bindings = drawlist_material_bindings.flat_heap();
  for (_size bi = 0; bi < bindings.size();) {
    if (bindings[bi].context.first == dl) {
      // a copy, the heap moves its entries; another one lands on this place
      const structs::weighted<drawlist_binding> bind = bindings[bi];
      drawlist_material_bindings.remove(bind);
    } else {
      ++bi;
    }
  }

  ::scene::visual::drawable* drwbl = dl->drawable_type();
  delete dl;
  release_drawable(drwbl);
}

void
scene::clear_drawlists()
{
  ::scene::visual::effects::unregister_from_scene(this);
  for (drawable_binding& bind : drawable_bindings) {
    bind.first->unbind();
    bind.first->uninit();
  }
  drawable_bindings.clear();
  for (::scene::visual::drawlist* dl : drawlists) {
    delete dl;
  }
  drawlists.clear();
  drawlist_material_bindings.clear();
  m_draw_order_old = true;
  m_draw_order.clear();
}

void
scene::clear_drawlists_for_drawable(::scene::visual::drawable* drwbl)
{
  if (drwbl == NULL) {
    return;
  }
  for (_size di = drawlists.size(); di > 0; --di) {
    if (drawlists[di - 1]->drawable_type() == drwbl) {
      remove_drawlist(drawlists[di - 1]);
    }
  }
}

// collisions and raycasting
bool
scene::raycast(const geom::ray& ray,
               geom::collider* owncollider,
               geom::raycast_res& res)
{
  //  raycastRes = dynamic_collider_tree.raycast(ray, owncollider, res);  //
  // dynamic tree raycasting is not working.
  // if (!raycastRes) {
  bool raycastRes = static_collider_tree.raycast(ray, owncollider, res);
  //}
  return raycastRes;
}

void
scene::connect_collider(geom::collider* collider)
{
  if (collider == NULL || collider->ctx == NULL) {
    return;
  }
  geom::container_tree* containerTree = NULL;
  switch (collider->ctx->object_type) {
    case data::game_object::OBJTYPE_STATIC: {
      containerTree = &static_collider_tree;
    } break;
    case data::game_object::OBJTYPE_ANIM_STATIC: {
      containerTree = &animated_collider_tree;
    } break;
    case data::game_object::OBJTYPE_ANIM_MOVING: {
      containerTree = &dynamic_collider_tree;
    } break;
  }
  containerTree->add(collider, true);
}

void
scene::show_all_drawables_for_editor()
{
  for (::scene::visual::drawlist* dl : drawlists) {
    const structs::list<::scene::visual::drawable_instance*>& insts =
      dl->instances();
    for (_size ii = 0; ii < insts.size(); ++ii) {
      if (insts[ii] == NULL) {
        continue;
      }
      // soft deleted objects must stay hidden, the editor force-show would
      // otherwise resurrect them on the very next frame
      if (insts[ii]->ctx != NULL && !insts[ii]->ctx->is_alive()) {
        continue;
      }
      insts[ii]->set_visibility_fast(true);
    }
  }
}

void
scene::connect_drawable_inst(::scene::visual::drawable_instance* drawableInst)
{
  if (drawableInst == NULL || drawableInst->ctx == NULL) {
    return;
  }

  if (mDYN_CAST(::scene::visual::billboard*, drawableInst) != NULL ||
      mDYN_CAST(::scene::visual::text_label*, drawableInst) != NULL) {
    return;
  }

  ::scene::visual::drawlist* existingList = drawableInst->drawlist->ref;
  if (existingList != NULL) {
    const _size idx = drawableInst->drawlist->drawlist_index;
    if (idx != cNPOS && idx < existingList->size() &&
        existingList->instances()[idx] == drawableInst) {
      return;
    }
    drawableInst->drawlist.set(::scene::visual::drawlist_ref());
  }

  if (drawableInst->drawable() == NULL) {
    return;
  }

  drawableInst->set_drawlist(
    get_drawlist(drawableInst->drawable(),
                 256,
                 drawableInst->drawlist()->drawlist_requirements));
}

void
scene::register_scene_light(::scene::light* lght)
{
  if (lght == NULL) {
    return;
  }
  if (lights.find(lght) != lights.end()) {
    return;
  }
  lights.push_back(lght);
}

void
scene::unregister_scene_light(::scene::light* lght)
{
  if (lght == NULL) {
    return;
  }
  lights.remove(lights.find(lght));
}

void
scene::register_scene_probe_grid(
  ::scene::visual::effects::gi_probe_grid_ctl* grid)
{
  if (grid == NULL) {
    return;
  }
  if (gi_probe_grids.find(grid) != gi_probe_grids.end()) {
    return;
  }
  gi_probe_grids.push_back(grid);
}

void
scene::unregister_scene_probe_grid(
  ::scene::visual::effects::gi_probe_grid_ctl* grid)
{
  if (grid == NULL) {
    return;
  }
  gi_probe_grids.remove(gi_probe_grids.find(grid));
}

::scene::visual::effects::gi_probe_grid_ctl*
scene::find_active_probe_grid() const
{
  for (int i = 0; i < gi_probe_grids.size(); ++i) {
    ::scene::visual::effects::gi_probe_grid_ctl* grid = gi_probe_grids[i];
    if (grid != NULL && grid->enabled && grid->is_baked()) {
      return grid;
    }
  }
  return NULL;
}

void
scene::connect_light_ctl(data::game_object* obj)
{
  if (obj == NULL || !obj->is_alive()) {
    return;
  }
  ::scene::light_ctl* lctl = obj->light_ctl().ref();
  if (lctl == NULL) {
    return;
  }
  geom::transform* tr = obj->transform().ref();
  if (tr != NULL) {
    tr->recompute_transform(false);
  }
  lctl->ensure_scene_connected();
}

void
scene::connect_probe_grid_ctl(data::game_object* obj)
{
  if (obj == NULL) {
    return;
  }
  ::scene::visual::effects::gi_probe_grid_ctl* grid =
    obj->gi_probe_grid().ref();
  if (grid == NULL) {
    return;
  }
  ::scene::scene_node* node = obj->scene_node().ref();
  if (node != NULL) {
    node->set_active_scene(this);
  }
  register_scene_probe_grid(grid);
  grid->paused_update();
  grid->load_baked_file();
}

data::game_object*
scene::spawn_og(const structs::string& ogPath)
{
  data::og_definition* definition = data::og_definition::get_or_load(ogPath);
  if (definition == NULL) {
    mLOG(platf::log_type::ERROR, "Can't load \"%s\".", ogPath.cstr());
    return NULL;
  }

  // before the objects, the lights look up their room in it
  if (definition->visibility_graph_json() != NULL) {
    visibility.merge_from_json(*definition->visibility_graph_json());
  }

  data::game_object* host = new data::game_object(
    data::NULL_GOID, data::game_object::OBJTYPE_STATIC, ogPath);
  host->set(new geom::transform(), true, true);
  host->set_alive(true, true);
  add_game_object(host, true);
  root_object()->add_child_node(host, false);
  connect_object_to_scene(host);
  definition->create_instance(host);
  host->og_instance()->sync_instance_visuals(true);
  host->update(0.0f, true);
  return host;
}

void
scene::connect_object_to_scene(data::game_object* obj)
{
  ASSERT(obj != NULL);
  ASSERT(obj->id != data::NULL_GOID);

  if (!obj->is_alive()) {
    return;
  }

  if (!scene_owns_object(this, obj)) {
    return;
  }

  const bool skipNodeChanged = true;

  // collider
  geom::collider* coll = NULL;
  if (obj->og_instance().ref() != NULL) {
    coll = obj->og_instance()->collider();
  } else {
    coll = obj->collider().ref();
  }
  connect_collider(coll);

  // drawable
  ::scene::visual::drawable_instance* drawableInst = obj->drawable_inst().ref();
  connect_drawable_inst(drawableInst);

  // scene node
  ::scene::scene_node* sceneNode = obj->scene_node().ref();
  if (sceneNode == NULL) {
    obj->set(new scene_node(this), true, skipNodeChanged);
  }
  sceneNode = obj->scene_node().ref();
  sceneNode->set_active_scene(this);

  connect_light_ctl(obj);
  connect_probe_grid_ctl(obj);

}

void
scene::on_post_object_added(data::game_object* obj, bool update)
{
  if (!scene_owns_object(this, obj)) {
    return;
  }
  ASSERT(obj != NULL);
  ASSERT(obj->id != data::NULL_GOID);

  connect_object_to_scene(obj);

  data::named_objects_graph::on_post_object_added(obj, update);

  // trigger added event
  trigger_event(::scene::SCENE_NODE_ADDED_EVENT, obj);
}

void
scene::on_post_object_changed(data::game_object* obj)
{
  if (!scene_owns_object(this, obj) || !obj->is_alive()) {
    return;
  }
  data::named_objects_graph::on_post_object_changed(obj);

  connect_object_to_scene(obj);

  // trigger updated event
  trigger_event(::scene::SCENE_NODE_CHANGED_EVENT, obj);
}
void
scene::on_pre_object_removed(data::game_object* obj)
{
  if (!scene_owns_object(this, obj)) {
    return;
  }
  data::named_objects_graph::on_pre_object_removed(obj);

  // trigger deleted event
  trigger_event(::scene::SCENE_NODE_DELETED_EVENT, obj);
}

void
scene::trigger_event(const scene_event_type typ, void* args)
{

  for (auto ritt = __receivers.begin(); ritt != __receivers.end(); ritt++) {
    if ((*ritt) == NULL) {
      continue;
    }
    (*ritt)->on_event(typ, args);
  }
}

} // namespace scene