#include "./light.h"

#include "../../data/objects/object.h"
#include "../../game/game.h"
#include "../../geom/boxes/aabb.h"
#include "../../geom/collisions/colliders/collider.h"
#include "../../geom/transform.h"
#include "../../physics/objects/body.h"
#include "../armature/armature_ctl_instance.h"
#include "../visual/meshes/box.h"
#include "../visual/meshes/meshinstance.h"
#include "../visual/meshes/uvsphere.h"

namespace scene {

::scene::visual::mesh* light::light_mesh_box = NULL;

unsigned int
next_light_caster_stamp()
{
  static unsigned int s_stamp = 0;
  return ++s_stamp;
}
::scene::visual::mesh* light::light_mesh_sphere = NULL;

void
light::init_meshes()
{
  if (light_mesh_sphere != NULL || game_instance == NULL ||
      game_instance->assets == NULL) {
    return;
  }

  ::scene::visual::material* lightProjMaterial =
    game_instance->assets->get_resource<::scene::visual::material>(
      "__light_proj_mat");
  if (lightProjMaterial == NULL) {
    return;
  }

  const math::vec3 bsize = math::vec3(1.0f);
  light_mesh_box =
    new ::scene::visual::box_mesh("__lights_box_mesh", bsize, lightProjMaterial);
  light_mesh_sphere = new ::scene::visual::uv_sphere_mesh(
    "__lights_sphere_mesh", lightProjMaterial, 8, 8, 1.0f);
}

bool
light::are_meshes_ready()
{
  return light_mesh_sphere != NULL;
}

light::light(light_id id_,
             light_type lightType,
             ::scene::camera* projectorCamera,
             gl::texture* shadowMap,
             const math::vec3& col,
             float power)
  : enabled(true)
  , cast_shadows(true)
  , use_dynamic_shadow(true)
  , static_shadow_dirty(true)
  , static_shadow_baked(false)
  , omni_shadow_baked(false)
  , sun_cascade_bake_valid(false)
  , range(30.0f)
  , spot_angle_deg(45.0f)
  , visibility_area_id(cNPOS)
  , shadowmap(shadowMap)
  , shadowmap_dynamic(NULL)
  , projection_mask(NULL)
  , projector_camera(projectorCamera)
  , light_volume_mesh(NULL)
  , light_color_power(math::vec4(col.x, col.y, col.z, power))
  , id(id_)
  , kind(lightType)
  , owner(NULL)
  , m_baked_static_signature(0)
  , m_cached_static_signature(0)
{
  for (int fi = 0; fi < OMNI_FACE_COUNT; fi++) {
    omni_face_projview[fi].identity();
  }
  for (int ci = 0; ci < SUN_CASCADE_COUNT; ci++) {
    sun_cascade_projview[ci].identity();
    sun_cascade_splits[ci] = 0.0f;
    sun_cascade_min_ls[ci] = cVEC_ZERO;
    sun_cascade_max_ls[ci] = cVEC_ZERO;
  }
  sun_cascade_light_right = cGLOBAL_VEC_SIDE;
  sun_cascade_light_up = cGLOBAL_VEC_UP;
  sun_cascade_light_forward = cGLOBAL_VEC_FORWARD;
  static_shadow_projview.identity();
  sun_world_projview.identity();
  m_caster_stamp = next_light_caster_stamp();
  switch (kind) {
    case LIGHT_TYPE_OMNI:
    case LIGHT_TYPE_PROJ:
    case LIGHT_TYPE_PROJ_CONE: {
      if (light::light_mesh_sphere != NULL) {
        light_volume_mesh =
          new ::scene::visual::mesh_instance(*light::light_mesh_sphere);
      }
    } break;
    case LIGHT_TYPE_SUN: {
      light_volume_mesh = NULL;
    } break;
    default: {
      ASSERT(false);
    } break;
  }
}

light::~light()
{
  mSAFE_DELETE(light_volume_mesh);
  mSAFE_DELETE(sun_world_map);
}

void
light::sync_from_camera()
{
  if (projector_camera == NULL) {
    return;
  }
  projector_camera->recompute_basis_vectors();
}

void
light::mark_static_shadow_dirty()
{
  static_shadow_dirty = true;
  sun_cascade_bake_valid = false;
}

static void
hash_vec3(_size& h, const math::vec3& v)
{
  h ^= (_size)(v.x * 73856093.0f) ^ (_size)(v.y * 19349663.0f) ^
       (_size)(v.z * 83492791.0f);
}

static _size
hash_caster_object(data::game_object* obj)
{
  if (obj == NULL) {
    return 0;
  }
  _size h = (_size)(uintptr_t)obj;
  geom::transform* tr = obj->transform().ref();
  if (tr != NULL) {
    tr->recompute_transform(false);
    hash_vec3(h, tr->world().pos());
    const math::quat& r = tr->world().rot();
    h ^= (_size)(r.x * 12345.0f) ^ (_size)(r.y * 67890.0f) ^
         (_size)(r.z * 24680.0f) ^ (_size)(r.w * 13579.0f);
  }
  geom::collider* coll = obj->collider().ref();
  if (coll != NULL) {
    const geom::aabb box = coll->aabound();
    hash_vec3(h, box.center());
    hash_vec3(h, box.half_length());
    if (coll->physicsEntity != NULL) {
      hash_vec3(h, coll->physicsEntity->position);
      const math::quat& bodyRot = coll->physicsEntity->quaternion;
      h ^= (_size)(bodyRot.x * 54321.0f) ^ (_size)(bodyRot.y * 98765.0f);
    }
  }
  return h;
}

static _size
compute_static_caster_signature(light* lght)
{
  _size sig = 0;
  for (int i = 0; i < lght->m_interact_static_objects.size(); i++) {
    sig ^= hash_caster_object(lght->m_interact_static_objects[i]);
  }
  return sig;
}

void
light::update_static_invalidation()
{
  m_cached_static_signature = compute_static_caster_signature(this);
  if (m_cached_static_signature != m_baked_static_signature) {
    mark_static_shadow_dirty();
  }
}

void
light::clear_caster_lists()
{
  m_interact_static_objects.clear_size();
  m_interact_anim_static.clear_size();
  m_interact_anim_moving.clear_size();
  m_caster_stamp = next_light_caster_stamp();
}

bool
light::has_dynamic_casters() const
{
  return m_interact_anim_static.size() > 0 ||
         m_interact_anim_moving.size() > 0;
}

} // namespace scene
