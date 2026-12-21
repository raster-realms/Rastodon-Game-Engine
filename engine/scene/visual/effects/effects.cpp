#include "./effects.h"

#include <engine/rend/rend.h>

#include "../../../game/game.h"
#include "../../../physics/clock.h"
#include "../../scene.h"
#include "../core/drawlist.h"
#include "../core/material.h"
#include "./decal_pool.h"
#include "./decal_visual.h"
#include "./billboard_draw_instance.h"
#include "./billboard_pool.h"
#include "./billboard_visual.h"
#include "./particle_emitter_instance.h"
#include "./particle_emitter_visual.h"
#include "./particle_pool.h"
#include "./trail_visual.h"

namespace scene {
namespace visual {
namespace effects {

static bool g_effects_initialized = false;
static particle_emitter_instance* g_particle_draw_instance = NULL;
static billboard_draw_instance* g_billboard_draw_instance = NULL;
static int g_effects_draw_filter = EFFECTS_DRAW_DEFAULT;
static gl::texture* g_decal_gbuffer_pos = NULL;
static gl::texture* g_decal_gbuffer_normal = NULL;

static ::scene::scene*
billboard_draw_instance_scene()
{
  if (g_billboard_draw_instance == NULL) {
    return NULL;
  }
  ::scene::visual::drawlist* drawlist = g_billboard_draw_instance->drawlist()->ref;
  if (drawlist == NULL) {
    return NULL;
  }
  return drawlist->owning_scene();
}

static void
reset_billboard_draw_instance()
{
  if (g_billboard_draw_instance == NULL) {
    return;
  }

  billboard_visual* visual = billboard_visual::instance();
  if (visual != NULL && visual->is_bound()) {
    visual->unbind();
  }

  mSAFE_DELETE(g_billboard_draw_instance);
}

static ::scene::scene*
particle_draw_instance_scene()
{
  if (g_particle_draw_instance == NULL) {
    return NULL;
  }
  ::scene::visual::drawlist* drawlist = g_particle_draw_instance->drawlist()->ref;
  if (drawlist == NULL) {
    return NULL;
  }
  return drawlist->owning_scene();
}

static void
reset_particle_draw_instance()
{
  if (g_particle_draw_instance == NULL) {
    return;
  }

  particle_emitter_visual* visual = particle_emitter_visual::instance();
  if (visual != NULL && visual->is_bound()) {
    visual->unbind();
  }

  mSAFE_DELETE(g_particle_draw_instance);
}

static void
bind_drawlist_materials(::scene::scene* scene, ::scene::visual::drawlist* dl)
{
  if (scene == NULL || dl == NULL) {
    return;
  }
  const ::scene::visual::material_refs_list& mats = dl->material_refs();
  if (mats.size() == 0) {
    return;
  }
  const auto& heap = scene->drawlist_material_bindings.flat_heap();
  for (_size mbi = 0; mbi < mats.size(); mbi++) {
    bool found = false;
    for (_size hi = 0; hi < heap.size(); hi++) {
      if (heap[hi].context.first == dl && heap[hi].context.second == mbi) {
        found = true;
        break;
      }
    }
    if (found) {
      continue;
    }
    ::scene::visual::material* mat = mats[mbi].as_material();
    if (mat == NULL) {
      continue;
    }
    ::scene::drawlist_binding bind(dl, mbi);
    scene->drawlist_material_bindings.insert(
      structs::weighted<::scene::drawlist_binding>(bind, mat->priority));
  }
}

static void
ensure_particle_draw_instance(::scene::scene* scene)
{
  if (scene == NULL || !g_effects_initialized) {
    return;
  }

  if (g_particle_draw_instance != NULL) {
    if (particle_draw_instance_scene() == scene) {
      return;
    }
    reset_particle_draw_instance();
  }

  ::scene::visual::drawlist* drawlist = scene->get_drawlist(
    particle_emitter_visual::instance(), 64);
  if (drawlist == NULL) {
    return;
  }
  drawlist->call_on_instance_draw = true;
  g_particle_draw_instance = new particle_emitter_instance(*drawlist);
  g_particle_draw_instance->show();
}

static void
ensure_billboard_draw_instance(::scene::scene* scene)
{
  if (scene == NULL || !g_effects_initialized) {
    return;
  }

  if (g_billboard_draw_instance != NULL) {
    if (billboard_draw_instance_scene() == scene) {
      return;
    }
    reset_billboard_draw_instance();
  }

  ::scene::visual::drawlist* drawlist = scene->get_drawlist(
    billboard_visual::instance(), 64);
  if (drawlist == NULL) {
    return;
  }
  drawlist->call_on_instance_draw = true;
  g_billboard_draw_instance = new billboard_draw_instance(*drawlist);
  g_billboard_draw_instance->sun_bake_caster = true;
  g_billboard_draw_instance->show();
}

static bool
billboard_draw_instance_registered()
{
  if (g_billboard_draw_instance == NULL) {
    return false;
  }

  ::scene::visual::drawlist* dl = g_billboard_draw_instance->drawlist()->ref;
  const _size idx = g_billboard_draw_instance->drawlist()->drawlist_index;
  if (dl == NULL || idx == cNPOS || idx >= dl->size()) {
    return false;
  }
  return dl->instances()[idx] == g_billboard_draw_instance;
}

void
init_effects_visuals()
{
  if (game_instance == NULL || game_instance->assets == NULL ||
      game_instance->graphics == NULL || rend::context() == NULL) {
    return;
  }

  ::scene::visual::material** trail_mat =
    game_instance->assets->materials_map["__trail_mat"];
  ::scene::visual::material** particle_mat =
    game_instance->assets->materials_map["__particle_emitter_mat"];
  ::scene::visual::material** decal_mat =
    game_instance->assets->materials_map["__decal_mat"];
  ::scene::visual::material** billboard_mat =
    game_instance->assets->materials_map["__billboard_pool_mat"];
  ASSERT(trail_mat != NULL && particle_mat != NULL && decal_mat != NULL &&
         billboard_mat != NULL);
  if (trail_mat == NULL || particle_mat == NULL || decal_mat == NULL ||
      billboard_mat == NULL || *trail_mat == NULL || *particle_mat == NULL ||
      *decal_mat == NULL || *billboard_mat == NULL) {
    return;
  }

  if (trail_visual::instance()->default_material_refs().size() == 0) {
    trail_visual::instance()->add_material_ref(*trail_mat);
  }
  if (particle_emitter_visual::instance()->default_material_refs().size() == 0) {
    particle_emitter_visual::instance()->add_material_ref(*particle_mat);
  }
  if (decal_visual::instance()->default_material_refs().size() == 0) {
    decal_visual::instance()->add_material_ref(*decal_mat);
  }
  if (billboard_visual::instance()->default_material_refs().size() == 0) {
    billboard_visual::instance()->add_material_ref(*billboard_mat);
  }

  trail_visual::instance()->init();
  particle_emitter_visual::instance()->init();
  decal_visual::instance()->init();
  billboard_visual::instance()->init();
  if (!g_effects_initialized) {
    particle_pool::get().init();
    decal_pool::get().init();
    billboard_pool::get().init();
  }

  g_effects_initialized = true;
}

bool
are_effects_visuals_ready()
{
  return g_effects_initialized && game_instance != NULL &&
         game_instance->graphics != NULL &&
         decal_visual::instance()->default_material_refs().size() > 0;
}

void
unregister_from_scene(::scene::scene* scene)
{
  if (scene == NULL) {
    return;
  }

  if (particle_draw_instance_scene() == scene) {
    reset_particle_draw_instance();
  }
  if (billboard_draw_instance_scene() == scene) {
    reset_billboard_draw_instance();
  }
  decal_pool::get().reset_scene(scene);

  trail_visual* trail_visual_ = trail_visual::instance();
  if (trail_visual_ != NULL && trail_visual_->is_bound()) {
    trail_visual_->unbind();
  }
  particle_emitter_visual* particle_visual_ =
    particle_emitter_visual::instance();
  if (particle_visual_ != NULL && particle_visual_->is_bound()) {
    particle_visual_->unbind();
  }
  decal_visual* decal_visual_ = decal_visual::instance();
  if (decal_visual_ != NULL && decal_visual_->is_bound()) {
    decal_visual_->unbind();
  }
  billboard_visual* billboard_visual_ = billboard_visual::instance();
  if (billboard_visual_ != NULL && billboard_visual_->is_bound()) {
    billboard_visual_->unbind();
  }
}

void
register_with_scene(::scene::scene* scene)
{
  if (!are_effects_visuals_ready()) {
    init_effects_visuals();
  }
  if (!are_effects_visuals_ready() || scene == NULL) {
    return;
  }

  trail_visual::instance()->init();
  particle_emitter_visual::instance()->init();
  decal_visual::instance()->init();
  billboard_visual::instance()->init();

  scene->get_drawlist(trail_visual::instance(), 64);
  scene->get_drawlist(particle_emitter_visual::instance(), 64);
  scene->get_drawlist(decal_visual::instance(), MAX_DECAL_POOL);
  scene->get_drawlist(billboard_visual::instance(), 64);

  ensure_particle_draw_instance(scene);
  ensure_billboard_draw_instance(scene);
  decal_pool::get().ensure(scene);

  for (::scene::visual::drawlist* dl : scene->drawlists) {
    if (dl->drawable_type() == trail_visual::instance() ||
        dl->drawable_type() == particle_emitter_visual::instance() ||
        dl->drawable_type() == decal_visual::instance() ||
        dl->drawable_type() == billboard_visual::instance()) {
      dl->call_on_instance_draw = true;
      bind_drawlist_materials(scene, dl);
    }
  }
}

void
begin_particle_frame()
{
  particle_pool::get().begin_frame();
  billboard_pool::get().begin_frame();
}

static bool
particle_draw_instance_registered()
{
  if (g_particle_draw_instance == NULL) {
    return false;
  }

  ::scene::visual::drawlist* dl = g_particle_draw_instance->drawlist()->ref;
  const _size idx = g_particle_draw_instance->drawlist()->drawlist_index;
  if (dl == NULL || idx == cNPOS || idx >= dl->size()) {
    return false;
  }
  return dl->instances()[idx] == g_particle_draw_instance;
}

static bool g_effects_paused = false;

void
set_effects_paused(bool paused)
{
  g_effects_paused = paused;
}

bool
effects_paused()
{
  return g_effects_paused;
}

void
end_particle_frame()
{
  ::scene::scene* scene = ::scene::scene::active_scene;
  if (scene != NULL) {
    ensure_particle_draw_instance(scene);
    ensure_billboard_draw_instance(scene);
    decal_pool::get().ensure(scene);
  }

  if (!g_effects_paused) {
    particle_pool::get().simulate();
  }
  billboard_pool::get().end_frame();
  if (!g_effects_paused) {
    decal_pool::get().update(physics::clock::global.dt);
  }

  if (billboard_draw_instance_registered()) {
    g_billboard_draw_instance->set_visibility_fast(true);
  }

  if (!particle_draw_instance_registered()) {
    return;
  }

  g_particle_draw_instance->set_visibility_fast(true);
}

void
draw_billboards_for_sun_bake()
{
  if (!billboard_draw_instance_registered() || game_instance == NULL || game_instance->assets == NULL) {
    return;
  }
  ::scene::visual::material** mat = game_instance->assets->materials_map["__billboard_pool_mat"];
  if (mat == NULL || *mat == NULL) {
    return;
  }
  prepare_billboard_draw();
  g_billboard_draw_instance->on_instance_draw(*mat);
}

void
prepare_billboard_draw()
{
  billboard_pool::get().resync_fixed_screen_labels();
  billboard_pool::get().upload_if_dirty();
}

void
set_effects_draw_filter(int mode)
{
  g_effects_draw_filter = mode;
}

int
effects_draw_filter()
{
  return g_effects_draw_filter;
}

void
begin_deferred_decal_pass(gl::texture* pos, gl::texture* nrm)
{
  g_decal_gbuffer_pos = pos;
  g_decal_gbuffer_normal = nrm;
}

void
end_deferred_decal_pass()
{
  g_decal_gbuffer_pos = NULL;
  g_decal_gbuffer_normal = NULL;
}

gl::texture*
deferred_decal_gbuffer_pos()
{
  return g_decal_gbuffer_pos;
}

gl::texture*
deferred_decal_gbuffer_normal()
{
  return g_decal_gbuffer_normal;
}

bool
is_effects_drawable(const ::scene::visual::drawable* drawableType)
{
  if (drawableType == NULL) {
    return false;
  }
  return drawableType == trail_visual::instance() ||
         drawableType == particle_emitter_visual::instance() ||
         drawableType == decal_visual::instance() ||
         drawableType == billboard_visual::instance();
}

bool
is_decal_drawable(const ::scene::visual::drawable* drawableType)
{
  return drawableType != NULL && drawableType == decal_visual::instance();
}

void
uninit_effects_visuals()
{
  if (!g_effects_initialized) {
    return;
  }

  reset_particle_draw_instance();
  reset_billboard_draw_instance();
  particle_pool::get().uninit();
  decal_pool::get().uninit();
  billboard_pool::get().uninit();

  trail_visual::instance()->uninit();
  particle_emitter_visual::instance()->uninit();
  decal_visual::instance()->uninit();
  billboard_visual::instance()->uninit();

  g_effects_initialized = false;
}

} // namespace effects
} // namespace visual
} // namespace scene
