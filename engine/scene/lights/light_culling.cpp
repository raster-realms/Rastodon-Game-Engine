#include "./light_culling.h"

#include "../../data/memstore/memstore.h"
#include "../../data/objects/object.h"
#include "../../game/game.h"
#include "../../geom/collisions/aabbtree.h"
#include "../../geom/collisions/arbiter/arbiter.h"
#include "../../geom/frustrum.h"
#include "../../geom/sphere.h"
#include "../../geom/transform.h"
#include "../scene.h"
#include "../visual/core/drawable_instance.h"
#include "../visual/core/drawlist.h"
#include "../visual/debug/functions.h"
#include "../visual/meshes/mesh.h"
#include "../visual/meshes/meshinstance.h"
#include "./light_omni.h"
#include "./lightctl.h"
#include "./sun_light.h"

#include "../../settings.h"
#include <engine/rend/helpers.h>


namespace scene {

void
apply_shadow_pass_cull_state()
{
  rend::context_ifc* ctx = rend::context();
  const bool backFaceCull =
    global_settings != NULL &&
    global_settings->rendering.shadow_back_face_cull;
  if (backFaceCull) {
    ctx->set_cull_face(true);
    ctx->set_cull_mode(rend::cull_mode::CULL_BACK);
  } else {
    ctx->set_cull_face(false);
    ctx->set_cull_mode(rend::cull_mode::CULL_NONE);
  }
}

void
begin_shadow_depth_pass()
{
  rend::context_ifc* ctx = rend::context();
  apply_shadow_pass_cull_state();
  ctx->set_depth_test(true);
  ctx->set_depth_mask(true);
  ctx->set_depth_func(rend::depth_func::DEPTHFUNC_LESS);
  ctx->set_clear_depth(1.0f);
  ctx->set_color_mask(false, false, false, false);
  ctx->set_polygon_offset(true, 1.0f, 1.5f);
}

void
end_shadow_depth_pass()
{
  rend::context_ifc* ctx = rend::context();
  ctx->set_polygon_offset(false, 0.0f, 0.0f);
  ctx->set_color_mask(true, true, true, true);
}

void
restore_shadow_framebuffer()
{
  if (game_instance == NULL) {
    return;
  }
  deferred_render_ctx* graphics = as_deferred_render_ctx(game_instance->graphics);
  if (graphics == NULL || graphics->fb_shadow == NULL) {
    return;
  }
  gl::texture* defaultDepth =
    data::memstore::get_resource_ref("__default_shadow_depthmap")
      .as_texture();
  if (defaultDepth != NULL) {
    graphics->fb_shadow->set_depthmap_texture(defaultDepth,
                                                             false);
  }
}

static void
sync_light_projector_camera(::scene::light* lght, bool forShadowBake)
{
  if (lght == NULL) {
    return;
  }
  if (lght->owner != NULL) {
    ::scene::light_ctl* lctl = lght->owner->light_ctl().ref();
    if (lctl != NULL) {
      if (forShadowBake) {
        lctl->sync_projector_camera_for_bake();
      } else {
        lctl->sync_projector_camera();
      }
      return;
    }
  }
  if (lght->projector_camera != NULL) {
    ::scene::camera* cam = lght->projector_camera;
    cam->recompute_view_mat4();
    cam->recompute_projection_mat4(cam->aspect);
  }
}

static bool
is_shadow_caster_for_pass(data::game_object* obj, shadow_pass_type passType)
{
  if (obj == NULL) {
    return false;
  }
  if (obj->drawable_inst().ref() != NULL && obj->drawable_inst()->no_shadow_cast) {
    return false;
  }
  switch (passType) {
    case SHADOW_PASS_STATIC:
      return obj->object_type == data::game_object::OBJTYPE_STATIC;
    case SHADOW_PASS_DYNAMIC:
      return obj->object_type == data::game_object::OBJTYPE_ANIM_STATIC ||
             obj->object_type == data::game_object::OBJTYPE_ANIM_MOVING;
    case SHADOW_PASS_ALL:
      return obj->object_type == data::game_object::OBJTYPE_STATIC ||
             obj->object_type == data::game_object::OBJTYPE_ANIM_STATIC ||
             obj->object_type == data::game_object::OBJTYPE_ANIM_MOVING;
    default:
      return false;
  }
}

static float
shadow_caster_bounds_radius(data::game_object* obj)
{
  geom::collider* coll = obj != NULL ? obj->collider().ref() : NULL;
  if (coll != NULL) {
    return math::fmax(coll->aabound().half_length().length(), 0.25f);
  }

  float baseRadius = 2.0f;
  if (obj != NULL && obj->drawable_inst().ref() != NULL) {
    ::scene::visual::mesh_instance* meshInst = mDYN_CAST(
      ::scene::visual::mesh_instance*, obj->drawable_inst().ref());
    if (meshInst != NULL) {
      ::scene::visual::mesh* mesh = meshInst->get_mesh();
      math::vec3 center;
      float radius;
      if (mesh != NULL && mesh->local_bounds(center, radius)) {
        baseRadius = math::fmax(radius, 0.25f);
      }
    }
  }

  geom::transform* tr = obj != NULL ? obj->transform().ref() : NULL;
  if (tr != NULL) {
    tr->recompute_transform(false);
    const math::mat3& scl = tr->world().scale();
    const float scaleFactor =
      math::fmax(math::fmax(scl.e00, scl.e11), scl.e22);
    baseRadius *= math::fmax(scaleFactor, 1.0f);
  }

  return math::fmax(baseRadius, 2.0f);
}

// the world bounding sphere of a caster: its collider's box, else its
// mesh's vertices (a mesh built in world space sits at the origin, so the
// object's position alone says nothing of where it is), else a guess around
// its position
static geom::sphere
shadow_caster_world_sphere_now(data::game_object* obj);

static geom::sphere
shadow_caster_world_sphere(data::game_object* obj)
{
  ::scene::visual::drawable_instance* inst = obj->drawable_inst().ref();
  geom::transform* tr = obj->transform().ref();
  if (inst == NULL || tr == NULL || inst->drawable() == NULL || obj->collider().ref() != NULL) {
    return shadow_caster_world_sphere_now(obj);
  }
  tr->recompute_transform(false);
  const math::basis& at = tr->world();
  const math::basis& was = inst->caster_sphere_at;
  const ::scene::visual::drawable* shape = inst->drawable();
  if (inst->caster_sphere_of != shape || inst->caster_sphere_shape != shape->m_shape_changes ||
      !(was.pos() == at.pos()) || !(was.rot() == at.rot()) ||
      !(was.scale() == at.scale())) {
    const geom::sphere now = shadow_caster_world_sphere_now(obj);
    inst->caster_sphere_of = shape;
    inst->caster_sphere_shape = shape->m_shape_changes;
    inst->caster_sphere_at = at;
    inst->caster_sphere = math::vec4(now.basis.pos().x, now.basis.pos().y, now.basis.pos().z, now.radius);
  }
  const math::vec4& s = inst->caster_sphere;
  return geom::sphere(math::vec3(s.x, s.y, s.z), s.w);
}

static geom::sphere
shadow_caster_world_sphere_now(data::game_object* obj)
{
  geom::collider* coll = obj->collider().ref();
  if (coll != NULL) {
    const geom::aabb box = coll->aabound();
    return geom::sphere(box.center(), math::fmax(box.half_length().length(), 0.25f));
  }

  math::vec3 pos = cVEC_ZERO;
  float scaleFactor = 1.0f;
  geom::transform* tr = obj->transform().ref();
  if (tr != NULL) {
    tr->recompute_transform(false);
    pos = tr->world().pos();
    const math::mat3 scl = tr->world().scale();
    scaleFactor = math::fmax(math::fmax(math::fmax(scl.e00, scl.e11), scl.e22), 0.01f);
  }

  ::scene::visual::mesh_instance* meshInst =
    obj->drawable_inst().ref() != NULL
      ? mDYN_CAST(::scene::visual::mesh_instance*, obj->drawable_inst().ref())
      : NULL;
  ::scene::visual::mesh* mesh = meshInst != NULL ? meshInst->get_mesh() : NULL;
  math::vec3 localCenter;
  float localRadius = 0.0f;
  if (mesh != NULL && mesh->local_bounds(localCenter, localRadius)) {
    const math::vec3 worldCenter =
      tr != NULL ? tr->world().transf_vec(localCenter) : localCenter;
    return geom::sphere(worldCenter, math::fmax(localRadius * scaleFactor, 0.25f));
  }
  return geom::sphere(pos, shadow_caster_bounds_radius(obj));
}

static bool
shadow_caster_intersects_frustum(data::game_object* obj,
                                 const geom::frustrum& frustum)
{
  if (obj == NULL) {
    return false;
  }

  geom::collider* coll = obj->collider().ref();
  if (coll != NULL) {
    return geom::collisions::arbiter::intersects(frustum, coll->aabound());
  }

  if (obj->drawable_inst().ref() == NULL) {
    return false;
  }
  return geom::collisions::arbiter::intersects(frustum, shadow_caster_world_sphere(obj));
}

// can its shadow fall where it is seen (its box or ball against the planes)
static bool
shadow_caster_in_reach(data::game_object* obj, const shadow_reach& reach)
{
  geom::collider* coll = obj->collider().ref();
  math::vec3 center, half = cVEC_ZERO;
  float radius = 0.0f;
  if (coll != NULL) {
    const geom::aabb box = coll->aabound();
    center = (box.vmin() + box.vmax()) * 0.5f;
    half = (box.vmax() - box.vmin()) * 0.5f;
  } else {
    const geom::sphere ball = shadow_caster_world_sphere(obj);
    center = ball.basis.pos();
    radius = ball.radius;
  }
  for (int i = 0; i < reach.count; ++i) {
    const math::vec4& p = reach.planes[i];
    const float out = p.x * center.x + p.y * center.y + p.z * center.z + p.w;
    const float size = radius + fabsf(p.x) * half.x + fabsf(p.y) * half.y + fabsf(p.z) * half.z;
    if (out > size) {
      return false;
    }
  }
  return true;
}

// shown for a shadow pass, only if hidden (culled from the view), and then
// listed so clear_light_shadow_visibility hides it again after the bakes
static void track_shadow_visible(light* lght, data::game_object* obj);

static void
show_for_shadow(light* lght, data::game_object* obj)
{
  ::scene::visual::drawable_instance* inst = obj->drawable_inst().ref();
  if (inst->is_visible()) {
    return;
  }
  inst->set_visibility_fast(true);
  track_shadow_visible(lght, obj);
}

// a new stamp each time a light's list is cleared, unique across lights
static unsigned int s_shadow_track_stamp = 0;

static void
track_shadow_visible(light* lght, data::game_object* obj)
{
  if (lght == NULL || obj == NULL || obj->drawable_inst().ref() == NULL) {
    return;
  }
  if (lght->m_shadow_track_stamp == 0) {
    lght->m_shadow_track_stamp = ++s_shadow_track_stamp;
  }
  // listed already this time round: a flag, not a search of the list
  ::scene::visual::drawable_instance* inst = obj->drawable_inst().ref();
  if (inst->shadow_track_stamp == lght->m_shadow_track_stamp) {
    return;
  }
  inst->shadow_track_stamp = lght->m_shadow_track_stamp;
  lght->m_last_shadow_visible.push_back(obj);
}

static void
show_shadow_casters_from_interaction_lists(light* lght,
                                           shadow_pass_type passType)
{
  if (lght == NULL) {
    return;
  }

  auto showList = [&](structs::list<data::game_object*>& objs) {
    for (int i = 0; i < objs.size(); ++i) {
      data::game_object* obj = objs[i];
      if (obj == NULL || !obj->is_alive() ||
          obj->drawable_inst().ref() == NULL ||
          !is_shadow_caster_for_pass(obj, passType)) {
        continue;
      }
      show_for_shadow(lght, obj);
    }
  };

  switch (passType) {
    case SHADOW_PASS_STATIC: {
      showList(lght->m_interact_static_objects);
    } break;
    case SHADOW_PASS_DYNAMIC: {
      showList(lght->m_interact_anim_static);
      showList(lght->m_interact_anim_moving);
    } break;
    case SHADOW_PASS_ALL: {
      showList(lght->m_interact_static_objects);
      showList(lght->m_interact_anim_static);
      showList(lght->m_interact_anim_moving);
    } break;
    default: {
      break;
    }
  }
}

static void
show_shadow_caster_list(structs::list<data::game_object*>& objs,
                        shadow_pass_type passType)
{
  for (int i = 0; i < objs.size(); ++i) {
    data::game_object* obj = objs[i];
    if (obj == NULL || !obj->is_alive() || obj->drawable_inst().ref() == NULL ||
        !is_shadow_caster_for_pass(obj, passType)) {
      continue;
    }
    obj->drawable_inst()->set_visibility_fast(true);
  }
}

static void
hide_shadow_caster_list(structs::list<data::game_object*>& objs)
{
  for (int i = 0; i < objs.size(); ++i) {
    data::game_object* obj = objs[i];
    if (obj != NULL && obj->drawable_inst().ref() != NULL) {
      obj->drawable_inst()->set_visibility_fast(false);
    }
  }
}

void
clear_light_shadow_visibility(light* lght)
{
  if (lght == NULL) {
    return;
  }

  for (int i = 0; i < lght->m_last_shadow_visible.size(); i++) {
    data::game_object* obj = lght->m_last_shadow_visible[i];
    if (obj != NULL && obj->drawable_inst().ref() != NULL) {
      obj->drawable_inst()->set_visibility_fast(false);
    }
  }
  lght->m_last_shadow_visible.clear_size();
  lght->m_shadow_track_stamp = ++s_shadow_track_stamp;
}

void
cull_drawables_for_shadow_pass(scene* scene,
                               light* lght,
                               ::scene::camera* viewCamForSun,
                               shadow_pass_type passType,
                               bool useProjectorFrustum)
{
  if (scene == NULL || lght == NULL) {
    return;
  }

  geom::aabb_tree::node_ref_list visibleList;

  if (!useProjectorFrustum &&
      lght->kind == light::LIGHT_TYPE_OMNI &&
      lght->projector_camera != NULL) {
    const math::vec3 lightPos = lght->projector_camera->pos();
    geom::sphere lightSphere(lightPos, lght->range);
    scene->static_collider_tree.intersects(&lightSphere, &visibleList);
    scene->animated_collider_tree.intersects(&lightSphere, &visibleList);
    scene->dynamic_collider_tree.intersects(&lightSphere, &visibleList);
  } else if (!useProjectorFrustum &&
             lght->kind == light::LIGHT_TYPE_SUN) {
    ::scene::camera* refCam =
      viewCamForSun != NULL ? viewCamForSun : scene->active_camera;
    if (refCam == NULL) {
      return;
    }
    const float radius = sun_shadow_cast_distance(lght);
    geom::sphere shadowSphere(refCam->pos(), radius);
    scene->static_collider_tree.intersects(&shadowSphere, &visibleList);
    scene->animated_collider_tree.intersects(&shadowSphere, &visibleList);
    scene->dynamic_collider_tree.intersects(&shadowSphere, &visibleList);
  } else if (lght->projector_camera != NULL) {
    geom::frustrum lightFrustum;
    lightFrustum.recomputePlanes(
      lght->projector_camera->get_projection_view_mat4());
    scene->static_collider_tree.intersects(&lightFrustum, &visibleList);
    scene->animated_collider_tree.intersects(&lightFrustum, &visibleList);
    scene->dynamic_collider_tree.intersects(&lightFrustum, &visibleList);
  }

  for (int i = 0; i < visibleList.size(); ++i) {
    if (visibleList[i]->collider == NULL) {
      continue;
    }
    geom::collider* visObjColl = visibleList[i]->collider;
    data::game_object* obj = visObjColl->ctx;
    if (obj == NULL || !obj->is_alive() ||
        !is_shadow_caster_for_pass(obj, passType) ||
        obj->drawable_inst().ref() == NULL) {
      continue;
    }
    show_for_shadow(lght, obj);
  }

  show_shadow_casters_from_interaction_lists(lght, passType);
}

void
prepare_shadow_caster_visibility(light* lght, shadow_pass_type passType)
{
  if (lght == NULL) {
    return;
  }
  begin_shadow_draw_filter(lght, passType, NULL);
}

void
prepare_shadow_caster_visibility_frustum(light* lght,
                                         shadow_pass_type passType,
                                         const geom::frustrum& frustum,
                                         const shadow_reach* reach)
{
  if (lght == NULL) {
    return;
  }
  begin_shadow_draw_filter(lght, passType, &frustum, reach);
}

void
finish_static_shadow_draw(scene* scene, light* lght, ::scene::camera* viewCam)
{
  (void)lght;
  if (scene != NULL && viewCam != NULL) {
    scene->active_camera = viewCam;
  }
}

static void
register_shadow_caster(data::game_object* obj, light* lght)
{
  if (obj == NULL || lght == NULL || obj->drawable_inst().ref() == NULL) {
    return;
  }

  ::scene::visual::drawable_instance* inst = obj->drawable_inst().ref();
  if (inst->no_shadow_cast || inst->caster_stamp == lght->m_caster_stamp) {
    return; // never a caster, or listed already: a flag, not a search
  }

  switch (obj->object_type) {
    case data::game_object::OBJTYPE_STATIC: {
      lght->m_interact_static_objects.push_back(obj);
    } break;
    case data::game_object::OBJTYPE_ANIM_STATIC: {
      lght->m_interact_anim_static.push_back(obj);
    } break;
    case data::game_object::OBJTYPE_ANIM_MOVING: {
      lght->m_interact_anim_moving.push_back(obj);
    } break;
    default: {
      return;
    }
  }
  inst->caster_stamp = lght->m_caster_stamp;
}

// how far from the camera static casters go into the sun's cascades: its
// whole shadow distance (the baked world map holds only the trees)
static float
sun_static_caster_radius(const light* lght)
{
  return sun_shadow_cast_distance(lght);
}

static bool
is_shadow_caster_object(data::game_object* obj)
{
  if (obj == NULL) {
    return false;
  }
  switch (obj->object_type) {
    case data::game_object::OBJTYPE_STATIC:
    case data::game_object::OBJTYPE_ANIM_STATIC:
    case data::game_object::OBJTYPE_ANIM_MOVING:
      return true;
    default:
      return false;
  }
}

static float
shadow_caster_radius(data::game_object* obj)
{
  geom::collider* coll = obj != NULL ? obj->collider().ref() : NULL;
  if (coll != NULL) {
    return math::fmax(coll->aabound().half_length().length(), 0.25f);
  }

  float baseRadius = 2.0f;
  if (obj != NULL && obj->drawable_inst().ref() != NULL) {
    ::scene::visual::mesh_instance* meshInst = mDYN_CAST(
      ::scene::visual::mesh_instance*, obj->drawable_inst().ref());
    if (meshInst != NULL) {
      ::scene::visual::mesh* mesh = meshInst->get_mesh();
      math::vec3 center;
      float radius;
      if (mesh != NULL && mesh->local_bounds(center, radius)) {
        baseRadius = math::fmax(radius, 0.25f);
      }
    }
  }

  geom::transform* tr = obj != NULL ? obj->transform().ref() : NULL;
  if (tr != NULL) {
    tr->recompute_transform(false);
    const math::mat3& scl = tr->world().scale();
    const float scaleFactor =
      math::fmax(math::fmax(scl.e00, scl.e11), scl.e22);
    baseRadius *= math::fmax(scaleFactor, 1.0f);
  }

  return math::fmax(baseRadius, 2.0f);
}

static geom::sphere
shadow_caster_bounds_sphere(data::game_object* obj)
{
  return shadow_caster_world_sphere(obj);
}

static void
refresh_object_caster_armature(data::game_object* obj)
{
  if (obj == NULL || obj->drawable_inst().ref() == NULL) {
    return;
  }
  ::scene::visual::mesh_instance* meshInst =
    mDYN_CAST(::scene::visual::mesh_instance*, obj->drawable_inst().ref());
  if (meshInst == NULL || meshInst->armature_ctl_instance.ref() == NULL) {
    return;
  }
  meshInst->armature_ctl_instance->update(0.0f);
}

static void
refresh_caster_armatures(light* lght)
{
  if (lght == NULL) {
    return;
  }
  for (int i = 0; i < lght->m_interact_static_objects.size(); i++) {
    refresh_object_caster_armature(lght->m_interact_static_objects[i]);
  }
  for (int i = 0; i < lght->m_interact_anim_static.size(); i++) {
    refresh_object_caster_armature(lght->m_interact_anim_static[i]);
  }
  for (int i = 0; i < lght->m_interact_anim_moving.size(); i++) {
    refresh_object_caster_armature(lght->m_interact_anim_moving[i]);
  }
}

static void
visit_colliderless_casters_sphere(data::game_object* obj,
                                  light* lght,
                                  geom::sphere& volume)
{
  if (obj == NULL || !obj->is_alive()) {
    return;
  }

  if (obj->collider().ref() == NULL && is_shadow_caster_object(obj) &&
      obj->drawable_inst().ref() != NULL) {
    geom::sphere bounds = shadow_caster_bounds_sphere(obj);
    if (geom::collisions::arbiter::intersects(volume, bounds)) {
      register_shadow_caster(obj, lght);
    }
  }

  for (int chi = 0; chi < obj->child_objects().size(); ++chi) {
    visit_colliderless_casters_sphere(obj->child_objects()[chi], lght, volume);
  }
}

static void
visit_colliderless_casters_frustum(data::game_object* obj,
                                   light* lght,
                                   geom::frustrum& volume)
{
  if (obj == NULL || !obj->is_alive()) {
    return;
  }

  if (obj->collider().ref() == NULL && is_shadow_caster_object(obj) &&
      obj->drawable_inst().ref() != NULL) {
    geom::sphere bounds = shadow_caster_bounds_sphere(obj);
    if (geom::collisions::arbiter::intersects(volume, bounds)) {
      register_shadow_caster(obj, lght);
    }
  }

  for (int chi = 0; chi < obj->child_objects().size(); ++chi) {
    visit_colliderless_casters_frustum(obj->child_objects()[chi], lght, volume);
  }
}

// the sun's casters without a collider: the static ones within its static
// caster radius, the moving ones within its whole shadow distance
static void
visit_colliderless_casters_sun(data::game_object* obj,
                               light* lght,
                               geom::sphere& volume,
                               geom::sphere& staticVolume)
{
  if (obj == NULL || !obj->is_alive()) {
    return;
  }

  if (obj->collider().ref() == NULL && is_shadow_caster_object(obj) &&
      obj->drawable_inst().ref() != NULL &&
      !obj->drawable_inst()->no_shadow_cast) {
    geom::sphere bounds = shadow_caster_bounds_sphere(obj);
    geom::sphere& within =
      obj->object_type == data::game_object::OBJTYPE_STATIC ? staticVolume : volume;
    if (geom::collisions::arbiter::intersects(within, bounds)) {
      register_shadow_caster(obj, lght);
    }
  }

  for (int chi = 0; chi < obj->child_objects().size(); ++chi) {
    visit_colliderless_casters_sun(obj->child_objects()[chi], lght, volume, staticVolume);
  }
}

static void
cull_colliderless_casters(scene* scene, light* lght)
{
  if (scene == NULL || lght == NULL || lght->projector_camera == NULL) {
    return;
  }

  const structs::list<data::game_object*>& roots =
    scene->objects();
  if (lght->kind == light::LIGHT_TYPE_OMNI) {
    const math::vec3 lightPos = lght->projector_camera->pos();
    geom::sphere lightSphere(lightPos, lght->range);
    for (int i = 0; i < roots.size(); ++i) {
      visit_colliderless_casters_sphere(roots[i], lght, lightSphere);
    }
    return;
  }

  if (lght->kind == light::LIGHT_TYPE_SUN) {
    if (scene->active_camera == NULL) {
      return;
    }
    const math::vec3 camPos = scene->active_camera->pos();
    geom::sphere shadowSphere(camPos, sun_shadow_cast_distance(lght));
    geom::sphere staticSphere(camPos, sun_static_caster_radius(lght));
    for (int i = 0; i < roots.size(); ++i) {
      visit_colliderless_casters_sun(roots[i], lght, shadowSphere, staticSphere);
    }
    return;
  }

  geom::frustrum lightFrustum;
  lightFrustum.recomputePlanes(
    lght->projector_camera->get_projection_view_mat4());
  for (int i = 0; i < roots.size(); ++i) {
    visit_colliderless_casters_frustum(roots[i], lght, lightFrustum);
  }
}

static void
add_caster_from_collider(geom::aabb_tree_node* node, light* lght)
{
  if (node == NULL || node->collider == NULL || lght == NULL) {
    return;
  }

  geom::collider* coll = node->collider;
  data::game_object* obj = coll->ctx;
  if (obj == NULL || !obj->is_alive()) {
    return;
  }
  if (obj->drawable_inst().ref() != NULL && obj->drawable_inst()->no_shadow_cast) {
    return; // hidden for good: never a caster
  }

  register_shadow_caster(obj, lght);
}

static void
cull_tree_casters(geom::container_tree& tree,
                  geom::frustrum& lightFrustum,
                  light* lght)
{
  geom::aabb_tree::node_ref_list visibleList;
  if (!tree.intersects(&lightFrustum, &visibleList)) {
    return;
  }

  for (int i = 0; i < visibleList.size(); i++) {
    add_caster_from_collider(visibleList[i], lght);
  }
}

static void
cull_tree_casters_sphere(geom::container_tree& tree,
                         geom::sphere& sphere,
                         light* lght)
{
  geom::aabb_tree::node_ref_list visibleList;
  if (!tree.intersects(&sphere, &visibleList)) {
    return;
  }

  for (int i = 0; i < visibleList.size(); i++) {
    add_caster_from_collider(visibleList[i], lght);
  }
}

void
cull_light_casters(scene* scene, light* lght)
{
  if (scene == NULL || lght == NULL || lght->projector_camera == NULL) {
    return;
  }

  lght->clear_caster_lists();

  if (lght->kind == light::LIGHT_TYPE_OMNI) {
    const math::vec3 lightPos = lght->projector_camera->pos();
    geom::sphere lightSphere(lightPos, lght->range);
    cull_tree_casters_sphere(scene->static_collider_tree, lightSphere, lght);
    cull_tree_casters_sphere(scene->animated_collider_tree, lightSphere, lght);
    cull_tree_casters_sphere(scene->dynamic_collider_tree, lightSphere, lght);
    return;
  }

  if (lght->kind == light::LIGHT_TYPE_SUN) {
    if (scene->active_camera == NULL) {
      return;
    }
    const math::vec3 camPos = scene->active_camera->pos();
    const float radius = sun_shadow_cast_distance(lght);
    geom::sphere shadowSphere(camPos, radius);
    geom::sphere staticSphere(camPos, sun_static_caster_radius(lght));
    cull_tree_casters_sphere(scene->static_collider_tree, staticSphere, lght);
    cull_tree_casters_sphere(scene->animated_collider_tree, shadowSphere, lght);
    cull_tree_casters_sphere(scene->dynamic_collider_tree, shadowSphere, lght);
    return;
  }

  geom::frustrum lightFrustum;
  lightFrustum.recomputePlanes(
    lght->projector_camera->get_projection_view_mat4());

  cull_tree_casters(scene->static_collider_tree, lightFrustum, lght);
  cull_tree_casters(scene->animated_collider_tree, lightFrustum, lght);
  cull_tree_casters(scene->dynamic_collider_tree, lightFrustum, lght);
}

void
cull_colliderless_light_casters(scene* scene, light* lght)
{
  cull_colliderless_casters(scene, lght);
}

void
gather_static_casters_in_frustum(scene* scene, light* lght, geom::frustrum& frustum)
{
  if (scene == NULL || lght == NULL) {
    return;
  }
  lght->clear_caster_lists();
  cull_tree_casters(scene->static_collider_tree, frustum, lght);
  const structs::list<data::game_object*>& roots =
    scene->objects();
  for (int i = 0; i < roots.size(); ++i) {
    visit_colliderless_casters_frustum(roots[i], lght, frustum);
  }
  show_shadow_casters_from_interaction_lists(lght, SHADOW_PASS_STATIC);
}

static bool s_sun_billboard_bake = false;
static math::vec3 s_sun_billboard_dir;

void
begin_sun_billboard_bake(const math::vec3& sunDirection)
{
  s_sun_billboard_bake = true;
  s_sun_billboard_dir = sunDirection;
}

void
end_sun_billboard_bake()
{
  s_sun_billboard_bake = false;
}

bool
sun_billboard_bake(math::vec3& outSunDirection)
{
  outSunDirection = s_sun_billboard_dir;
  return s_sun_billboard_bake;
}

static void
refresh_caster_armatures_for_list(structs::list<data::game_object*>& objs)
{
  for (int i = 0; i < objs.size(); i++) {
    refresh_object_caster_armature(objs[i]);
  }
}

void
refresh_light_caster_armatures(light* lght)
{
  refresh_caster_armatures(lght);
}

void
refresh_light_caster_armatures(light* lght, shadow_pass_type passType)
{
  if (lght == NULL) {
    return;
  }
  switch (passType) {
    case SHADOW_PASS_STATIC: {
      refresh_caster_armatures_for_list(lght->m_interact_static_objects);
    } break;
    case SHADOW_PASS_DYNAMIC: {
      refresh_caster_armatures_for_list(lght->m_interact_anim_static);
      refresh_caster_armatures_for_list(lght->m_interact_anim_moving);
    } break;
    case SHADOW_PASS_ALL: {
      refresh_caster_armatures(lght);
    } break;
    default: {
      break;
    }
  }
}

static void
set_shadow_visible_for_list(structs::list<data::game_object*>& objs,
                            light* lght,
                            bool isVisible)
{
  for (int i = 0; i < objs.size(); i++) {
    data::game_object* obj = objs[i];
    if (obj == NULL || obj->drawable_inst().ref() == NULL) {
      continue;
    }
    obj->drawable_inst()->set_visibility_fast(isVisible);
    if (isVisible) {
      if (lght->m_last_shadow_visible.find(obj) ==
          lght->m_last_shadow_visible.end()) {
        lght->m_last_shadow_visible.push_back(obj);
      }
    }
  }
}

void
apply_light_shadow_visibility(light* lght, shadow_pass_type passType)
{
  if (lght == NULL) {
    return;
  }

  clear_light_shadow_visibility(lght);

  switch (passType) {
    case SHADOW_PASS_STATIC: {
      set_shadow_visible_for_list(lght->m_interact_static_objects, lght, true);
    } break;
    case SHADOW_PASS_DYNAMIC: {
      set_shadow_visible_for_list(lght->m_interact_anim_static, lght, true);
      set_shadow_visible_for_list(lght->m_interact_anim_moving, lght, true);
    } break;
    case SHADOW_PASS_ALL: {
      set_shadow_visible_for_list(lght->m_interact_static_objects, lght, true);
      set_shadow_visible_for_list(lght->m_interact_anim_static, lght, true);
      set_shadow_visible_for_list(lght->m_interact_anim_moving, lght, true);
    } break;
    default: {
      break;
    }
  }
}

static struct ShadowDrawFilterState
{
  bool active;
  light* lght;
  shadow_pass_type passType;
  geom::frustrum frustum;
  bool use_frustum;
  shadow_reach reach;
} s_shadow_draw_filter = { false, NULL, SHADOW_PASS_STATIC, geom::frustrum(), false, shadow_reach() };

// a new one for each shadow draw
static unsigned int s_shadow_draw_stamp = 0;

static bool
is_object_in_light_caster_lists(light* lght, data::game_object* obj)
{
  if (lght == NULL || obj == NULL || obj->drawable_inst().ref() == NULL) {
    return false;
  }
  return obj->drawable_inst()->caster_stamp == lght->m_caster_stamp;
}

bool
shadow_draw_filter_active()
{
  return s_shadow_draw_filter.active;
}

bool
should_draw_shadow_caster(data::game_object* obj)
{
  if (!s_shadow_draw_filter.active) {
    return true;
  }
  if (obj == NULL) {
    return false;
  }
  light* lght = s_shadow_draw_filter.lght;
  if (lght == NULL || !obj->is_alive() || obj->drawable_inst().ref() == NULL ||
      !is_object_in_light_caster_lists(lght, obj) ||
      !is_shadow_caster_for_pass(obj, s_shadow_draw_filter.passType)) {
    return false;
  }
  if (s_shadow_draw_filter.use_frustum) {
    ::scene::visual::drawable_instance* inst = obj->drawable_inst().ref();
    if (inst->shadow_draw_stamp != s_shadow_draw_stamp) { // (asked a few times each draw)
      inst->shadow_draw_stamp = s_shadow_draw_stamp;
      inst->shadow_drawn = shadow_caster_intersects_frustum(obj, s_shadow_draw_filter.frustum) &&
                           shadow_caster_in_reach(obj, s_shadow_draw_filter.reach);
    }
    return inst->shadow_drawn;
  }
  return true;
}

bool
drawlist_has_visible_shadow_casters(::scene::visual::drawlist* drwlst)
{
  if (drwlst == NULL || !shadow_draw_filter_active()) {
    return true;
  }
  const _size visible_count = drwlst->size_visible();
  const structs::list<::scene::visual::drawable_instance*>& instances =
    drwlst->instances();
  for (_size obi = 0; obi < visible_count; ++obi) {
    ::scene::visual::drawable_instance* inst = instances[obi];
    if (inst != NULL && inst->sun_bake_caster && s_sun_billboard_bake) {
      return true;
    }
    if (inst == NULL || inst->ctx == NULL) {
      continue;
    }
    if (should_draw_shadow_caster(inst->ctx)) {
      return true;
    }
  }
  return false;
}

void
begin_shadow_draw_filter(light* lght,
                         shadow_pass_type passType,
                         const geom::frustrum* frustum,
                         const shadow_reach* reach)
{
  ++s_shadow_draw_stamp;
  s_shadow_draw_filter.active = lght != NULL;
  s_shadow_draw_filter.lght = lght;
  s_shadow_draw_filter.passType = passType;
  s_shadow_draw_filter.use_frustum = frustum != NULL;
  if (frustum != NULL) {
    s_shadow_draw_filter.frustum = *frustum;
  }
  s_shadow_draw_filter.reach = reach != NULL ? *reach : shadow_reach();
}

void
end_shadow_draw_filter()
{
  s_shadow_draw_filter.active = false;
  s_shadow_draw_filter.lght = NULL;
  s_shadow_draw_filter.use_frustum = false;
}

void
update_light_caster_invalidation(light* lght)
{
  if (lght == NULL) {
    return;
  }
  lght->update_static_invalidation();
}

void
bake_spot_static_shadow(scene* scene,
                        light* lght,
                        gl::framebuffer* shadowFb,
                        float dt,
                        float t)
{
  if (scene == NULL || lght == NULL || shadowFb == NULL ||
      lght->projector_camera == NULL || lght->shadowmap == NULL) {
    return;
  }

  ::scene::camera* sceneActiveCamera = scene->active_camera;
  ::scene::camera* lightCam = lght->projector_camera;
  sync_light_projector_camera(lght, true);
  scene->active_camera = lightCam;

  const int shadowW = (int)lght->shadowmap->width();
  const int shadowH = (int)lght->shadowmap->height();
  rend::context()->set_viewport({ 0, 0, shadowW, shadowH });

  begin_shadow_depth_pass();

  shadowFb->set_depthmap_texture(lght->shadowmap);
  rend::context()->clear_depth();

  cull_drawables_for_shadow_pass(
    scene, lght, sceneActiveCamera, SHADOW_PASS_STATIC, true);
  prepare_shadow_caster_visibility(lght, SHADOW_PASS_STATIC);
  scene->draw(dt, t, gl::shader_program::PROGRAM_SHADOWPASS);
  end_shadow_draw_filter();

  end_shadow_depth_pass();

  lght->static_shadow_projview = lightCam->get_projection_view_mat4();
  lght->static_shadow_baked = true;
  finish_static_shadow_draw(scene, lght, sceneActiveCamera);
}

static void
bake_omni_shadow_faces(scene* scene,
                       light* lght,
                       gl::framebuffer* shadowFb,
                       gl::texture* depthTex,
                       shadow_pass_type passType,
                       float dt,
                       float t)
{
  if (scene == NULL || lght == NULL || shadowFb == NULL ||
      lght->projector_camera == NULL || depthTex == NULL) {
    return;
  }

  const int expectedW =
    ::scene::LIGHT_OMNI_FACE_SIZE * ::scene::LIGHT_OMNI_FACE_COUNT;
  const int expectedH = ::scene::LIGHT_OMNI_FACE_SIZE;
  if ((int)depthTex->width() != expectedW ||
      (int)depthTex->height() != expectedH) {
    return;
  }

  ::scene::camera* sceneActiveCamera = scene->active_camera;
  sync_light_projector_camera(lght, true);
  ::scene::camera* lightCam = lght->projector_camera;
  const math::vec3 lightPos = lightCam->pos();
  const float znear = lightCam->znear;
  const float zfar = lightCam->zfar;

  shadowFb->set_depthmap_texture(depthTex);
  rend::context()->set_viewport(
    { 0, 0, (int)depthTex->width(), (int)depthTex->height() });

  begin_shadow_depth_pass();
  rend::context()->set_viewport(
    { 0, 0, (int)depthTex->width(), (int)depthTex->height() });
  rend::context()->clear_depth();

  cull_drawables_for_shadow_pass(
    scene, lght, sceneActiveCamera, passType, false);
  prepare_shadow_caster_visibility(lght, passType);

  for (int face = 0; face < LIGHT_OMNI_FACE_COUNT; face++) {
    int vx = 0;
    int vy = 0;
    int vw = 0;
    int vh = 0;
    omni_face_viewport(face, vx, vy, vw, vh);
    rend::context()->set_viewport({ vx, vy, vw, vh });

    setup_omni_shadow_face(lght->projector_camera, face, lightPos, znear, zfar);
    scene->active_camera = lght->projector_camera;
    lght->omni_face_projview[face] =
      lght->projector_camera->get_projection_view_mat4();

    scene->draw(dt, t, gl::shader_program::PROGRAM_SHADOWPASS);
  }

  end_shadow_draw_filter();

  end_shadow_depth_pass();
  if (passType == SHADOW_PASS_STATIC) {
    finish_static_shadow_draw(scene, lght, sceneActiveCamera);
  } else {
    scene->active_camera = sceneActiveCamera;
  }
}

bool
bake_omni_static_shadow(scene* scene,
                        light* lght,
                        gl::framebuffer* shadowFb,
                        float dt,
                        float t)
{
  if (scene == NULL || lght == NULL || shadowFb == NULL ||
      lght->projector_camera == NULL || lght->shadowmap == NULL) {
    return false;
  }

  const int expectedW =
    ::scene::LIGHT_OMNI_FACE_SIZE * ::scene::LIGHT_OMNI_FACE_COUNT;
  const int expectedH = ::scene::LIGHT_OMNI_FACE_SIZE;
  if ((int)lght->shadowmap->width() != expectedW ||
      (int)lght->shadowmap->height() != expectedH) {
    lght->omni_shadow_baked = false;
    return false;
  }

  bake_omni_shadow_faces(
    scene, lght, shadowFb, lght->shadowmap, SHADOW_PASS_STATIC, dt, t);
  lght->omni_shadow_baked = true;
  return true;
}

void
copy_shadow_depth(gl::texture* src, gl::texture* dst)
{
  (void)src;
  (void)dst;
}

void
bake_dynamic_shadow(scene* scene,
                    light* lght,
                    gl::framebuffer* shadowFb,
                    float dt,
                    float t)
{
  if (scene == NULL || lght == NULL || shadowFb == NULL ||
      lght->shadowmap_dynamic == NULL || lght->projector_camera == NULL) {
    return;
  }

  if (lght->kind == light::LIGHT_TYPE_OMNI) {
    bake_omni_shadow_faces(scene,
                           lght,
                           shadowFb,
                           lght->shadowmap_dynamic,
                           SHADOW_PASS_DYNAMIC,
                           dt,
                           t);
    return;
  }

  if (lght->kind == light::LIGHT_TYPE_SUN) {
    math::vec3 sunDir = cGLOBAL_VEC_FORWARD;
    if (lght->owner != NULL) {
      ::scene::light_ctl* sunCtl = lght->owner->light_ctl().ref();
      if (sunCtl != NULL) {
        sunDir = sunCtl->world_light_dir();
      }
    }
    bake_sun_cascaded_shadow_map(scene,
                                 lght,
                                 sunDir,
                                 lght->shadowmap_dynamic,
                                 shadowFb,
                                 SHADOW_PASS_DYNAMIC,
                                 false,
                                 dt,
                                 t);
    return;
  }

  ::scene::camera* sceneActiveCamera = scene->active_camera;
  ::scene::camera* lightCam = lght->projector_camera;
  sync_light_projector_camera(lght, true);
  scene->active_camera = lightCam;

  const int shadowW = (int)lght->shadowmap_dynamic->width();
  const int shadowH = (int)lght->shadowmap_dynamic->height();
  rend::context()->set_viewport({ 0, 0, shadowW, shadowH });

  begin_shadow_depth_pass();

  shadowFb->set_depthmap_texture(lght->shadowmap_dynamic);
  rend::context()->clear_depth();

  cull_drawables_for_shadow_pass(
    scene, lght, sceneActiveCamera, SHADOW_PASS_DYNAMIC, true);
  prepare_shadow_caster_visibility(lght, SHADOW_PASS_DYNAMIC);
  scene->draw(dt, t, gl::shader_program::PROGRAM_SHADOWPASS);
  end_shadow_draw_filter();

  end_shadow_depth_pass();

  scene->active_camera = sceneActiveCamera;
}

static bool
point_in_frustum(const geom::frustrum& fr, const math::vec3& p)
{
  for (int pi = 0; pi < 6; pi++) {
    if (fr.planes_[pi].xyz().dot(p) + fr.planes_[pi].w < 0.0f) {
      return false;
    }
  }
  return true;
}

bool
is_light_affecting_view(scene* scene, light* lght)
{
  if (scene == NULL || lght == NULL || lght->projector_camera == NULL ||
      scene->active_camera == NULL) {
    return false;
  }

  if (lght->kind == light::LIGHT_TYPE_SUN) {
    return true;
  }

  sync_light_projector_camera(lght, true);

  geom::frustrum viewFrustum;
  viewFrustum.recomputePlanes(scene->active_camera->get_projection_view_mat4());

  if (lght->kind == light::LIGHT_TYPE_OMNI) {
    const math::vec3 lightPos = lght->projector_camera->pos();
    const float influenceRadius = math::fmax(lght->range, 0.01f);
    geom::sphere lightSphere(lightPos, influenceRadius);
    return geom::collisions::arbiter::intersects(viewFrustum, lightSphere);
  }

  geom::frustrum lightFrustum;
  lightFrustum.recomputePlanes(
    lght->projector_camera->get_projection_view_mat4());

  ::scene::camera* viewCam = scene->active_camera;
  if (point_in_frustum(lightFrustum, viewCam->pos())) {
    return true;
  }
  if (point_in_frustum(viewFrustum, lght->projector_camera->pos())) {
    return true;
  }

  const math::vec3 viewDir = viewCam->dir();
  const float viewFar = math::fmin(viewCam->zfar, lght->range * 2.0f);
  const float viewSamples[4] = {
    viewCam->znear, viewFar * 0.25f, viewFar * 0.5f, viewFar
  };
  for (int i = 0; i < 4; i++) {
    if (point_in_frustum(lightFrustum,
                         viewCam->pos() + viewDir * viewSamples[i])) {
      return true;
    }
  }

  ::scene::camera* lightCam = lght->projector_camera;
  const math::vec3 lightDir = lightCam->dir();
  const float lightFar = math::fmin(lightCam->zfar, lght->range);
  if (point_in_frustum(viewFrustum,
                       lightCam->pos() + lightDir * lightFar * 0.5f)) {
    return true;
  }

  const math::vec3 lightPos = lightCam->pos();
  const float influenceRadius = math::fmax(lght->range, 0.01f);
  geom::sphere lightSphere(lightPos, influenceRadius);
  return geom::collisions::arbiter::intersects(viewFrustum, lightSphere);
}

bool
is_light_scheduled_active(scene* scene, light* lght)
{
  if (scene == NULL || lght == NULL || scene->active_camera == NULL) {
    return false;
  }

  if (global_settings != NULL && !global_settings->rendering.do_light_culling) {
    return true;
  }

  if (lght->kind == light::LIGHT_TYPE_SUN) {
    return true;
  }

  if (!is_light_affecting_view(scene, lght)) {
    return false;
  }

  if (scene->visibility.empty()) {
    return true;
  }

  const _size lightArea = lght->visibility_area_id;
  if (lightArea == cNPOS) {
    return true;
  }

  return scene->visibility.is_area_in_active_set(lightArea,
                                                 scene->active_camera->pos());
}

static math::vec3
projector_frustum_right(const math::vec3& viewDir)
{
  math::vec3 right = viewDir.cross(cGLOBAL_VEC_UP);
  if (right.length2() < 1e-8f) {
    right = viewDir.cross(cGLOBAL_VEC_SIDE);
    if (right.length2() < 1e-8f) {
      right = cGLOBAL_VEC_SIDE;
    }
  }
  return right.normal();
}

void
draw_lights_debug(scene* scene)
{
  if (scene == NULL) {
    return;
  }

  for (int li = 0; li < scene->lights.size(); ++li) {
    ::scene::light* lght = scene->lights[li];
    if (lght == NULL || !lght->enabled || lght->projector_camera == NULL) {
      continue;
    }

    data::game_object* owner = lght->owner;
    ::scene::light_ctl* lctl = (owner != NULL) ? owner->light_ctl().ref() : NULL;
    if (lctl != NULL && !lctl->enabled) {
      continue;
    }
    if (owner == NULL || owner->transform().ref() == NULL) {
      continue;
    }


    if (lctl != NULL) {
      lctl->sync_projector_camera();
    }

    ::scene::camera* cam = lght->projector_camera;
    cam->recompute_basis_vectors();

    math::vec4 color(lght->light_color_power.x,
                     lght->light_color_power.y,
                     lght->light_color_power.z,
                     1.0f);
    const float lineWidth = 1.5f;

    switch (lght->kind) {
      case light::LIGHT_TYPE_SUN: {
        color = math::vec4(0.35f, 1.0f, 0.2f, 1.0f);
        math::vec3 dir = cam->dir();
        math::vec3 right = cam->right();
        math::vec3 up = cam->up();
        math::basis lightBas;
        lightBas.set_pos(cam->pos());
        lightBas.set(-dir, up, -right);

        const float halfW = math::fmax(cam->ortho_half_w, 0.01f);
        const float halfH = math::fmax(cam->ortho_half_h, 0.01f);
        ::scene::visual::debug::draw_ortho_frustrum(lightBas,
                                                  halfW,
                                                  halfH,
                                                  cam->znear,
                                                  cam->zfar,
                                                  lineWidth,
                                                  true,
                                                  color);
      } break;
      case light::LIGHT_TYPE_PROJ:
      case light::LIGHT_TYPE_PROJ_CONE: {
        math::vec3 pos = cam->pos();
        math::vec3 dir = cam->dir();
        math::vec3 right = cam->right();
        math::vec3 up = cam->up();
        float znear = cam->znear;
        float zfar = cam->zfar;

        if (lctl != NULL && lctl->use_aim_target) {
          const math::vec3 toAim = lctl->aim_target - pos;
          const float aimDist = toAim.length();
          if (aimDist > 1e-4f) {
            dir = toAim / aimDist;
            right = projector_frustum_right(dir);
            up = right.cross(dir).normal();
            zfar = math::fmax(
              znear + 0.05f, math::fmin(zfar, aimDist * 2.0f));
          }
        }

        ::scene::visual::debug::draw_oriented_frustum(pos,
                                                     dir,
                                                     right,
                                                     up,
                                                     cam->fov,
                                                     znear,
                                                     zfar,
                                                     lineWidth,
                                                     false,
                                                     color);
      } break;
      default: {
        break;
      }
    }
  }
}

} // namespace scene
