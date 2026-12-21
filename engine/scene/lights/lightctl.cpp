#include "./lightctl.h"
#include <engine/rend/gl_constants.h>

#include "../../game/game.h"
#include "../../geom/transform.h"
#include "../../platf/functions.h"
#include "../scene.h"
#include "../visual/meshes/box.h"
#include "./light_omni.h"
#include "./sun_light.h"


namespace scene {

static gl::texture*
resolve_texture_by_name(const structs::string& texName)
{
  if (texName == NULL_STR || game_instance == NULL ||
      game_instance->assets == NULL) {
    return NULL;
  }
  return data::memstore::get_resource_ref(texName).as_texture();
}

static void
expected_shadowmap_dims(::scene::light::light_type type,
                        bool castShadows,
                        int& outW,
                        int& outH)
{
  if (type == ::scene::light::LIGHT_TYPE_OMNI && castShadows) {
    outW = ::scene::LIGHT_OMNI_FACE_SIZE * ::scene::LIGHT_OMNI_FACE_COUNT;
    outH = ::scene::LIGHT_OMNI_FACE_SIZE;
  } else if (type == ::scene::light::LIGHT_TYPE_SUN && castShadows) {
    outW = ::scene::sun_cascade_atlas_width();
    outH = ::scene::sun_cascade_atlas_height();
  } else {
    outW = 1024;
    outH = 1024;
  }
}

static bool
shadowmap_dims_match(gl::texture* tex,
                     ::scene::light::light_type type,
                     bool castShadows)
{
  if (tex == NULL) {
    return false;
  }
  int expectedW = 0;
  int expectedH = 0;
  expected_shadowmap_dims(type, castShadows, expectedW, expectedH);
  return (int)tex->width() == expectedW && (int)tex->height() == expectedH;
}

static structs::string
light_shadow_texture_key(data::game_object* obj, bool dynamicMap = false)
{
  structs::string key;
  if (obj != NULL) {
    char idBuf[48];
    platf::snprintf(idBuf,
                    sizeof(idBuf),
                    "%p_%u",
                    (const void*)obj,
                    (unsigned)obj->id.i);
    key = idBuf;
  }
  key += "_light_shadow";
  if (dynamicMap) {
    key += "_dynamic";
  }
  return key;
}

static gl::texture*
lookup_light_shadow_texture(data::game_object* obj, bool dynamicMap = false)
{
  if (obj == NULL || game_instance == NULL || game_instance->assets == NULL) {
    return NULL;
  }
  const structs::string key = light_shadow_texture_key(obj, dynamicMap);
  return data::memstore::get_resource_ref(key).as_texture();
}

static void
detach_shadow_from_framebuffer(gl::texture* tex)
{
  if (tex == NULL || game_instance == NULL) {
    return;
  }
  deferred_render_ctx* graphics = as_deferred_render_ctx(game_instance->graphics);
  if (graphics == NULL || graphics->fb_shadow == NULL) {
    return;
  }

  gl::framebuffer* shadowFb = graphics->fb_shadow;
  if (shadowFb->m_depth_texture != tex) {
    return;
  }

  gl::texture* defaultDepth =
    data::memstore::get_resource_ref("__default_shadow_depthmap")
      .as_texture();
  if (defaultDepth != NULL) {
    shadowFb->set_depthmap_texture(defaultDepth, false);
  }
}

static void
release_light_shadow_texture(const structs::string& storeKey, gl::texture* tex)
{
  if (tex == NULL) {
    return;
  }

  detach_shadow_from_framebuffer(tex);

  if (game_instance != NULL && game_instance->assets != NULL) {
    if (!storeKey.is_empty() &&
        game_instance->assets->release_runtime_texture(storeKey)) {
      return;
    }
    if (!tex->name.is_empty() && tex->name != storeKey &&
        game_instance->assets->release_runtime_texture(tex->name)) {
      return;
    }
  }

  mSAFE_DELETE(tex);
}

static gl::texture*
create_light_shadowmap(const structs::string& name)
{
  gl::texture::tex_params textpar_ = gl::texture::tex_params(
    rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::FILTER_NEAREST, rend::consts::FILTER_NEAREST);
#if ENV_PLATF == cENV_WEB
  gl::texture* tex = new gl::texture(name.cstr(),
                                     1024,
                                     1024,
                                     rend::consts::DEPTH_COMPONENT,
                                     rend::consts::DEPTH_COMPONENT16,
                                     rend::consts::UNSIGNED_SHORT,
                                     textpar_);
#else
  gl::texture* tex = new gl::texture(name.cstr(),
                                     1024,
                                     1024,
                                     rend::consts::DEPTH_COMPONENT,
                                     rend::consts::DEPTH_COMPONENT32F,
                                     rend::consts::FLOAT,
                                     textpar_);
#endif
  tex->configure_shadow_depth_sampler();
  return tex;
}

static gl::texture*
create_omni_shadow_atlas(const structs::string& name)
{
  const int atlasW = ::scene::LIGHT_OMNI_FACE_SIZE * ::scene::LIGHT_OMNI_FACE_COUNT;
  const int atlasH = ::scene::LIGHT_OMNI_FACE_SIZE;
  gl::texture::tex_params textpar_ = gl::texture::tex_params(
    rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::FILTER_NEAREST, rend::consts::FILTER_NEAREST);
#if ENV_PLATF == cENV_WEB
  gl::texture* tex = new gl::texture(name.cstr(),
                                     atlasW,
                                     atlasH,
                                     rend::consts::DEPTH_COMPONENT,
                                     rend::consts::DEPTH_COMPONENT16,
                                     rend::consts::UNSIGNED_SHORT,
                                     textpar_);
#else
  gl::texture* tex = new gl::texture(name.cstr(),
                                     atlasW,
                                     atlasH,
                                     rend::consts::DEPTH_COMPONENT,
                                     rend::consts::DEPTH_COMPONENT32F,
                                     rend::consts::FLOAT,
                                     textpar_);
#endif
  tex->configure_shadow_depth_sampler();
  return tex;
}

light_ctl::light_ctl(::scene::light::light_type type)
  : data::component((uint32)data::component_type::COMP_LIGHTCTL)
  , enabled(true)
  , cast_shadows(true)
  , use_dynamic_shadow(true)
  , light_type(type)
  , color(1.0f, 1.0f, 1.0f)
  , intensity(1.0f)
  , range(30.0f)
  , spot_angle_deg(45.0f)
  , area_id(cNPOS)
  , active_globally(false)
  , use_aim_target(false)
  , m_light(NULL)
  , m_camera(NULL)
  , m_shadowmap(NULL)
  , m_shadowmap_dynamic(NULL)
  , m_projection_mask(NULL)
  , m_registered(false)
  , m_last_sync_pos(cVEC_ZERO)
  , m_last_sync_rot(0.0f, 0.0f, 0.0f, 1.0f)
  , m_last_sync_aim(cVEC_ZERO)
  , m_has_last_sync(false)
  , m_last_view_cam_pos(cVEC_ZERO)
  , m_last_view_cam_dir(cGLOBAL_VEC_FORWARD)
  , m_last_view_cam_fov(0.0f)
  , m_last_view_cam_aspect(0.0f)
  , m_has_last_view_cam(false)
{
}

light_ctl::light_ctl(const light_ctl& orig)
  : data::component(orig)
  , enabled(orig.enabled)
  , cast_shadows(orig.cast_shadows)
  , use_dynamic_shadow(orig.use_dynamic_shadow)
  , light_type(orig.light_type)
  , color(orig.color)
  , intensity(orig.intensity)
  , range(orig.range)
  , spot_angle_deg(orig.spot_angle_deg)
  , area_id(orig.area_id)
  , active_globally(orig.active_globally)
  , projection_mask_name(orig.projection_mask_name)
  , aim_target(orig.aim_target)
  , use_aim_target(orig.use_aim_target)
  , m_light(NULL)
  , m_camera(NULL)
  , m_shadowmap(NULL)
  , m_shadowmap_dynamic(NULL)
  , m_projection_mask(NULL)
  , m_registered(false)
  , m_last_sync_pos(cVEC_ZERO)
  , m_last_sync_rot(0.0f, 0.0f, 0.0f, 1.0f)
  , m_last_sync_aim(cVEC_ZERO)
  , m_has_last_sync(false)
  , m_last_view_cam_pos(cVEC_ZERO)
  , m_last_view_cam_dir(cGLOBAL_VEC_FORWARD)
  , m_last_view_cam_fov(0.0f)
  , m_last_view_cam_aspect(0.0f)
  , m_has_last_view_cam(false)
{
  ctx = NULL;
}

light_ctl::~light_ctl()
{
  uninit();
}

void
light_ctl::init()
{
  ::scene::light::init_meshes();
  ensure_light_resources();
  register_with_scene();
  sync_projector_camera_for_bake();
  sync_light_properties();
}

void
light_ctl::ensure_scene_connected()
{
  if (m_light == NULL) {
    init();
    return;
  }
  register_with_scene();
  sync_light_properties();
}

void
light_ctl::uninit()
{
  unregister_from_scene();
  release_owned_resources();
}

void
light_ctl::reset()
{
  uninit();
}

void
light_ctl::ensure_light_resources()
{
  if (m_light != NULL) {
    if (m_light->kind != light_type) {
      unregister_from_scene();
      release_owned_resources();
    } else {
      m_shadowmap_store_key = light_shadow_texture_key(ctx, false);
      m_shadowmap_dynamic_store_key =
        use_dynamic_shadow ? light_shadow_texture_key(ctx, true)
                           : structs::string();
      m_shadowmap = lookup_light_shadow_texture(ctx, false);
      m_shadowmap_dynamic = lookup_light_shadow_texture(ctx, true);

      // (a light without shadows has no maps: they are 4 to 32 MB each)
      bool needsRebuild = false;
      if (!cast_shadows) {
        needsRebuild = m_shadowmap != NULL || m_shadowmap_dynamic != NULL;
      } else {
        needsRebuild =
          !shadowmap_dims_match(m_shadowmap, light_type, true) ||
          (use_dynamic_shadow &&
           !shadowmap_dims_match(m_shadowmap_dynamic, light_type, true));
      }

      if (!needsRebuild) {
        if (m_light->shadowmap != m_shadowmap) {
          m_light->shadowmap = m_shadowmap;
        }
        if (m_light->shadowmap_dynamic != m_shadowmap_dynamic) {
          m_light->shadowmap_dynamic = m_shadowmap_dynamic;
        }
        return;
      }

      unregister_from_scene();
      release_owned_resources();
    }
  }

  ::scene::light::init_meshes();

  const structs::string shadName = light_shadow_texture_key(ctx, false);
  m_shadowmap_store_key = shadName;
  m_shadowmap_dynamic_store_key = NULL_STR;

  float camFov = spot_angle_deg * 2.0f;
  ::scene::camera::cam_proj_type projType = ::scene::camera::CAM_PROJ_PERSP;
  const light_shadow_projection_params shadowProj =
    compute_light_shadow_projection(light_type, range);

  switch (light_type) {
    case ::scene::light::LIGHT_TYPE_SUN: {
      camFov = 90.0f;
      projType = ::scene::camera::CAM_PROJ_ORTHO;
    } break;
    case ::scene::light::LIGHT_TYPE_OMNI: {
      camFov = 90.0f;
    } break;
    default: {
      break;
    }
  }

  m_camera = new ::scene::camera(math::vec3(0.0f, 5.0f, 0.0f),
                               camFov,
                               1.0f,
                               shadowProj.znear,
                               shadowProj.zfar,
                               projType);
  if (light_type == ::scene::light::LIGHT_TYPE_SUN) {
    m_camera->ortho_half_w = shadowProj.ortho_half;
    m_camera->ortho_half_h = shadowProj.ortho_half;
  }

  if (!cast_shadows) {
    m_shadowmap = NULL;
  } else if (light_type == ::scene::light::LIGHT_TYPE_OMNI) {
    m_shadowmap = create_omni_shadow_atlas(shadName);
  } else if (light_type == ::scene::light::LIGHT_TYPE_SUN) {
    m_shadowmap = create_sun_cascade_atlas(shadName);
  } else {
    m_shadowmap = create_light_shadowmap(shadName);
  }
  if (m_shadowmap != NULL && game_instance != NULL && game_instance->assets != NULL) {
    game_instance->assets->add_texture(shadName, m_shadowmap);
  }

  if (use_dynamic_shadow && cast_shadows) {
    const structs::string dynName = light_shadow_texture_key(ctx, true);
    m_shadowmap_dynamic_store_key = dynName;
    if (light_type == ::scene::light::LIGHT_TYPE_OMNI) {
      m_shadowmap_dynamic = create_omni_shadow_atlas(dynName);
    } else if (light_type == ::scene::light::LIGHT_TYPE_SUN) {
      m_shadowmap_dynamic = create_sun_cascade_atlas(dynName);
    } else {
      m_shadowmap_dynamic = create_light_shadowmap(dynName);
    }
    if (game_instance != NULL && game_instance->assets != NULL) {
      game_instance->assets->add_texture(dynName, m_shadowmap_dynamic);
    }
  }

  m_light =
    new ::scene::light(0, light_type, m_camera, m_shadowmap, color, intensity);
  m_light->owner = ctx;
  m_light->range = range;
  m_light->spot_angle_deg = spot_angle_deg;
  m_light->enabled = enabled;
  m_light->cast_shadows = cast_shadows;
  m_light->use_dynamic_shadow = use_dynamic_shadow;
  m_light->shadowmap_dynamic = m_shadowmap_dynamic;

  if (projection_mask_name != NULL_STR) {
    gl::texture* maskTex = resolve_texture_by_name(projection_mask_name);
    if (maskTex != NULL) {
      m_projection_mask = maskTex;
      m_light->projection_mask = m_projection_mask;
    }
  }
}

void
light_ctl::release_owned_resources()
{
  if (m_light != NULL) {
    m_light->projector_camera = NULL;
    m_light->shadowmap = NULL;
    m_light->shadowmap_dynamic = NULL;
    m_light->projection_mask = NULL;
    m_light->owner = NULL;
    mSAFE_DELETE(m_light);
  }
  mSAFE_DELETE(m_camera);

  release_light_shadow_texture(m_shadowmap_store_key, m_shadowmap);
  release_light_shadow_texture(m_shadowmap_dynamic_store_key, m_shadowmap_dynamic);

  m_shadowmap = NULL;
  m_shadowmap_dynamic = NULL;
  m_projection_mask = NULL;
  m_shadowmap_store_key = NULL_STR;
  m_shadowmap_dynamic_store_key = NULL_STR;
}

void
light_ctl::register_with_scene()
{
  if (m_light == NULL || ctx == NULL) {
    return;
  }
  ::scene::scene* scn = NULL;
  if (ctx->scene_node().ref() != NULL) {
    scn = ctx->scene_node()->get_active_scene();
  }
  if (scn == NULL) {
    scn = ::scene::scene::active_scene;
  }
  if (scn == NULL) {
    return;
  }
  if (m_registered && scn->lights.find(m_light) != scn->lights.end()) {
    return;
  }
  m_registered = false;
  scn->register_scene_light(m_light);
  m_registered = true;
}

void
light_ctl::unregister_from_scene()
{
  if (!m_registered || m_light == NULL) {
    m_registered = false;
    return;
  }
  ::scene::scene* scn = ::scene::scene::active_scene;
  if (ctx != NULL && ctx->scene_node().ref() != NULL) {
    scn = ctx->scene_node()->get_active_scene();
  }
  if (scn != NULL) {
    scn->unregister_scene_light(m_light);
  }
  m_registered = false;
}

void
light_ctl::sync_projector_camera()
{
  sync_projector_matrices(false);
}

void
light_ctl::sync_projector_camera_for_bake()
{
  sync_projector_matrices(true);
}

math::vec3
light_ctl::world_light_dir() const
{
  if (ctx == NULL) {
    return cGLOBAL_VEC_FORWARD;
  }
  geom::transform* tr = ctx->transform().ref();
  if (tr == NULL) {
    return cGLOBAL_VEC_FORWARD;
  }
  tr->recompute_transform(false);
  return tr->world().dir();
}

void
light_ctl::sync_projector_matrices(bool markShadowDirty)
{
  if (m_camera == NULL || ctx == NULL) {
    return;
  }

  geom::transform* tr = ctx->transform().ref();
  if (tr == NULL) {
    return;
  }

  tr->recompute_transform(false);

  const math::basis& wb = tr->world();
  const math::vec3 fwd = wb.dir();
  const math::vec3 pos = wb.pos();
  const math::quat rot = wb.rot();

  m_camera->set_pos(pos);
  if (use_aim_target) {
    m_camera->set_look_at(aim_target);
  } else {
    m_camera->set_look_at(pos + fwd);
  }

  if (light_type == ::scene::light::LIGHT_TYPE_SUN) {
    ::scene::scene* scn = ::scene::scene::active_scene;
    if (markShadowDirty) {
      if (m_light != NULL && cast_shadows) {
        if (!m_has_last_sync || pos != m_last_sync_pos || rot != m_last_sync_rot) {
          m_light->mark_static_shadow_dirty();
          m_last_sync_pos = pos;
          m_last_sync_rot = rot;
          m_has_last_sync = true;
        }
      }
      if (scn != NULL && scn->active_camera != NULL && m_light != NULL) {
        ::scene::camera* viewCam = scn->active_camera;
        viewCam->recompute_basis_vectors();
        const math::vec3 viewPos = viewCam->pos();
        const math::vec3 viewDir = viewCam->dir();
        const float viewFov = viewCam->fov;
        const float viewAspect = viewCam->aspect;
        if (!m_has_last_view_cam || viewPos != m_last_view_cam_pos ||
            viewDir != m_last_view_cam_dir || viewFov != m_last_view_cam_fov ||
            viewAspect != m_last_view_cam_aspect) {
          m_light->mark_static_shadow_dirty();
          m_last_view_cam_pos = viewPos;
          m_last_view_cam_dir = viewDir;
          m_last_view_cam_fov = viewFov;
          m_last_view_cam_aspect = viewAspect;
          m_has_last_view_cam = true;
        }
      }
      const light_shadow_projection_params sunProj =
        compute_light_shadow_projection(light_type, range);
      if (scn != NULL && scn->active_camera != NULL) {
        ::scene::camera* viewCam = scn->active_camera;
        const math::vec3 viewFocus =
          viewCam->pos() +
          viewCam->dir() * math::fmax(viewCam->znear * 4.0f, 1.0f);
        const math::vec3 shadowCamPos = viewFocus - fwd * (sunProj.zfar * 0.5f);
        m_camera->set_pos(shadowCamPos);
        m_camera->set_look_at(viewFocus);
      }
    }
  } else if (m_light != NULL && cast_shadows) {
    const bool aimMoved =
      use_aim_target && aim_target != m_last_sync_aim;
    if (!m_has_last_sync || pos != m_last_sync_pos || rot != m_last_sync_rot ||
        aimMoved) {
      m_light->mark_static_shadow_dirty();
      m_last_sync_pos = pos;
      m_last_sync_rot = rot;
      m_last_sync_aim = aim_target;
      m_has_last_sync = true;
    }
  }

  m_camera->recompute_basis_vectors();
  m_camera->recompute_view_mat4();

  const light_shadow_projection_params shadowProj =
    compute_light_shadow_projection(light_type, range);

  switch (light_type) {
    case ::scene::light::LIGHT_TYPE_SUN: {
      m_camera->projection_type = ::scene::camera::CAM_PROJ_ORTHO;
      m_camera->aspect = 1.0f;
      m_camera->znear = shadowProj.znear;
      m_camera->zfar = shadowProj.zfar;
      m_camera->ortho_half_w = shadowProj.ortho_half;
      m_camera->ortho_half_h = shadowProj.ortho_half;
      const float half = shadowProj.ortho_half;
      m_camera->set_ortho_projection_mat4(
        -half, half, -half, half, shadowProj.znear, shadowProj.zfar);
    } break;
    case ::scene::light::LIGHT_TYPE_OMNI:
    case ::scene::light::LIGHT_TYPE_PROJ:
    case ::scene::light::LIGHT_TYPE_PROJ_CONE: {
      m_camera->projection_type = ::scene::camera::CAM_PROJ_PERSP;
      m_camera->ortho_half_w = 0.0f;
      m_camera->ortho_half_h = 0.0f;
      m_camera->fov = (light_type == ::scene::light::LIGHT_TYPE_OMNI)
                        ? 90.0f
                        : spot_angle_deg * 2.0f;
      m_camera->aspect = 1.0f;
      m_camera->znear = shadowProj.znear;
      m_camera->zfar = shadowProj.zfar;
      if (use_aim_target &&
          (light_type == ::scene::light::LIGHT_TYPE_PROJ ||
           light_type == ::scene::light::LIGHT_TYPE_PROJ_CONE)) {
        const math::vec3 toAim = aim_target - pos;
        const float aimDist = toAim.length();
        if (aimDist > 1e-4f) {
          m_camera->zfar = math::fmax(
            m_camera->znear + 0.05f,
            math::fmin(m_camera->zfar, aimDist * 2.0f));
        }
      }
      m_camera->recompute_projection_mat4(m_camera->aspect);
    } break;
    default: {
      break;
    }
  }

  if (m_light != NULL) {
    m_light->sync_from_camera();
  }
}

void
light_ctl::ensure_dynamic_shadowmap()
{
  if (m_light == NULL || !use_dynamic_shadow || !cast_shadows) {
    return;
  }

  m_shadowmap_dynamic = lookup_light_shadow_texture(ctx, true);
  m_shadowmap_dynamic_store_key = light_shadow_texture_key(ctx, true);

  if (m_shadowmap_dynamic != NULL &&
      shadowmap_dims_match(m_shadowmap_dynamic, light_type, true)) {
    m_light->shadowmap_dynamic = m_shadowmap_dynamic;
    return;
  }

  if (m_shadowmap_dynamic != NULL) {
    release_light_shadow_texture(m_shadowmap_dynamic_store_key, m_shadowmap_dynamic);
    m_shadowmap_dynamic = NULL;
  }

  const structs::string dynName = light_shadow_texture_key(ctx, true);
  m_shadowmap_dynamic_store_key = dynName;
  if (light_type == ::scene::light::LIGHT_TYPE_OMNI) {
    m_shadowmap_dynamic = create_omni_shadow_atlas(dynName);
  } else if (light_type == ::scene::light::LIGHT_TYPE_SUN) {
    m_shadowmap_dynamic = create_sun_cascade_atlas(dynName);
  } else {
    m_shadowmap_dynamic = create_light_shadowmap(dynName);
  }
  if (game_instance != NULL && game_instance->assets != NULL) {
    game_instance->assets->add_texture(dynName, m_shadowmap_dynamic);
  }
  m_light->shadowmap_dynamic = m_shadowmap_dynamic;
}

void
light_ctl::sync_light_properties()
{
  if (m_light == NULL) {
    return;
  }

  if (m_light->kind != light_type) {
    ensure_light_resources();
    if (m_light == NULL) {
      return;
    }
  }

  m_light->enabled = enabled;
  if (m_light->cast_shadows != cast_shadows) {
    if (cast_shadows) {
      m_light->mark_static_shadow_dirty();
    } else {
      m_light->static_shadow_baked = false;
      m_light->omni_shadow_baked = false;
      m_light->static_shadow_dirty = false;
    }
  } else if (m_light->use_dynamic_shadow != use_dynamic_shadow && use_dynamic_shadow) {
    m_light->mark_static_shadow_dirty();
  }
  m_light->cast_shadows = cast_shadows;
  m_light->use_dynamic_shadow = use_dynamic_shadow;
  if (m_light->range != range || m_light->spot_angle_deg != spot_angle_deg) {
    m_light->mark_static_shadow_dirty();
  }
  if (use_dynamic_shadow && cast_shadows) {
    ensure_dynamic_shadowmap();
  } else if (m_shadowmap_dynamic != NULL) {
    m_light->shadowmap_dynamic = NULL;
  }
  m_light->range = range;
  m_light->spot_angle_deg = spot_angle_deg;
  m_light->kind = light_type;
  if (light_type == ::scene::light::LIGHT_TYPE_SUN || active_globally) {
    m_light->visibility_area_id = cNPOS;
  } else {
    m_light->visibility_area_id = area_id;
    ::scene::scene* scn = ::scene::scene::active_scene;
    if (area_id == cNPOS && m_camera != NULL && scn != NULL &&
        !scn->visibility.empty()) {
      m_light->visibility_area_id =
        scn->visibility.find_area_at_point(m_camera->pos());
    }
  }

  m_light->light_color_power =
    math::vec4(color.x, color.y, color.z, enabled ? intensity : 0.0f);

  m_projection_mask = NULL;
  if (projection_mask_name != NULL_STR) {
    m_projection_mask = resolve_texture_by_name(projection_mask_name);
  }
  m_light->projection_mask = m_projection_mask;
}

void
light_ctl::refresh_runtime()
{
  if (!enabled) {
    return;
  }
  ensure_light_resources();
  register_with_scene();
  sync_projector_camera();
  sync_light_render_state();
  sync_light_properties();
}

void
light_ctl::sync_light_for_render()
{
  if (!enabled || m_light == NULL) {
    return;
  }
  sync_light_render_state();
  sync_light_properties();
  sync_projector_camera();
}

void
light_ctl::sync_light_render_state()
{
  if (m_light == NULL) {
    return;
  }
  m_light->shadowmap = m_shadowmap;
  m_light->shadowmap_dynamic = m_shadowmap_dynamic;
  m_light->projector_camera = m_camera;
  m_light->kind = light_type;
  m_light->cast_shadows = cast_shadows;
  m_light->use_dynamic_shadow = use_dynamic_shadow;
  for (int ci = 0; ci < 4; ++ci) {
    m_light->sun_cascade_split_set[ci] = sun_cascade_split_set[ci];
  }
  const bool worldStatic = light_type == ::scene::light::LIGHT_TYPE_SUN && sun_world_size > 0;
  if (m_light->sun_world_static != worldStatic || m_light->sun_world_size != sun_world_size ||
      m_light->sun_world_min != sun_world_min || m_light->sun_world_max != sun_world_max ||
      m_sun_world_synced_revision != sun_world_revision) {
    m_light->sun_world_static = worldStatic;
    m_light->sun_world_size = sun_world_size;
    m_light->sun_world_min = sun_world_min;
    m_light->sun_world_max = sun_world_max;
    m_light->sun_world_baked = false;
    m_light->static_shadow_baked = false;
    m_sun_world_synced_revision = sun_world_revision;
  }
}

bool
light_ctl::prepare_light_for_shadow_bake()
{
  if (!enabled) {
    return false;
  }
  ensure_light_resources();
  register_with_scene();
  if (m_light == NULL || m_camera == NULL) {
    return false;
  }

  m_shadowmap = lookup_light_shadow_texture(ctx, false);
  m_shadowmap_dynamic = lookup_light_shadow_texture(ctx, true);

  if (cast_shadows &&
      (m_shadowmap == NULL ||
       !shadowmap_dims_match(m_shadowmap, light_type, cast_shadows))) {
    unregister_from_scene();
    release_owned_resources();
    ensure_light_resources();
    register_with_scene();
    m_shadowmap = lookup_light_shadow_texture(ctx, false);
    m_shadowmap_dynamic = lookup_light_shadow_texture(ctx, true);
  }

  if (use_dynamic_shadow && cast_shadows &&
      (m_shadowmap_dynamic == NULL ||
       !shadowmap_dims_match(m_shadowmap_dynamic, light_type, true))) {
    ensure_dynamic_shadowmap();
    m_shadowmap_dynamic = lookup_light_shadow_texture(ctx, true);
  }

  sync_light_render_state();

  if (!cast_shadows || m_shadowmap == NULL) {
    return false;
  }
  return shadowmap_dims_match(m_shadowmap, light_type, cast_shadows);
}

void
light_ctl::rebuild_light_type(::scene::light::light_type newType)
{
  if (light_type == newType && m_light != NULL) {
    return;
  }
  light_type = newType;
  uninit();
  if (enabled) {
    init();
    if (m_light != NULL) {
      m_light->mark_static_shadow_dirty();
      m_light->static_shadow_baked = false;
      m_light->omni_shadow_baked = false;
    }
  }
}

void
light_ctl::update(const float dt)
{
  if (!enabled) {
    data::component::update(dt);
    return;
  }

  refresh_runtime();
  data::component::update(dt);
}

void
light_ctl::paused_update()
{
  if (!enabled) {
    data::component::paused_update();
    return;
  }

  refresh_runtime();
  data::component::paused_update();
}

void
light_ctl::to_json(data::json::object* changes_obj)
{
  if (!enabled) {
    (*changes_obj)["enabled"] = data::json::value(false);
  }
  if (!cast_shadows) {
    (*changes_obj)["cast_shadows"] = data::json::value(false);
  }
  if (!use_dynamic_shadow) {
    (*changes_obj)["use_dynamic_shadow"] = data::json::value(false);
  }
  if (light_type != ::scene::light::LIGHT_TYPE_PROJ_CONE) {
    (*changes_obj)["light_type"] = data::json::value((double)light_type);
  }
  if (color != math::vec3(1.0f)) {
    data::json::array colArr;
    colArr.push(data::json::value((double)color.x));
    colArr.push(data::json::value((double)color.y));
    colArr.push(data::json::value((double)color.z));
    (*changes_obj)["color"] = data::json::value(colArr);
  }
  if (intensity != 1.0f) {
    (*changes_obj)["intensity"] = data::json::value(intensity);
  }
  if (range != 30.0f) {
    (*changes_obj)["range"] = data::json::value(range);
  }
  if (spot_angle_deg != 45.0f) {
    (*changes_obj)["spot_angle_deg"] = data::json::value(spot_angle_deg);
  }
  if (area_id != cNPOS) {
    (*changes_obj)["area_id"] = data::json::value((double)area_id);
  }
  if (active_globally) {
    (*changes_obj)["active_globally"] = data::json::value(true);
  }
  if (projection_mask_name != NULL_STR) {
    (*changes_obj)["projection_mask"] =
      data::json::value(projection_mask_name.cstr());
  }
}

void
light_ctl::from_json(data::json::object* changes_obj)
{
  if ((*changes_obj)["enabled"].type() == data::json::value::TYPE_BOOLEAN) {
    enabled = (*changes_obj)["enabled"].unwrap<bool>();
  }
  if ((*changes_obj)["cast_shadows"].type() ==
      data::json::value::TYPE_BOOLEAN) {
    cast_shadows = (*changes_obj)["cast_shadows"].unwrap<bool>();
  }
  if ((*changes_obj)["use_dynamic_shadow"].type() ==
      data::json::value::TYPE_BOOLEAN) {
    use_dynamic_shadow = (*changes_obj)["use_dynamic_shadow"].unwrap<bool>();
  }
  if ((*changes_obj)["light_type"].type() == data::json::value::TYPE_NUMBER) {
    light_type = (::scene::light::light_type)(int)(*changes_obj)["light_type"]
                   .unwrap<double>();
  }
  if ((*changes_obj)["color"].type() == data::json::value::TYPE_ARRAY) {
    data::json::array& colArr =
      (*changes_obj)["color"].unwrap<data::json::array>();
    if (colArr.size() >= 3) {
      color.x = (float)colArr[0].unwrap<double>();
      color.y = (float)colArr[1].unwrap<double>();
      color.z = (float)colArr[2].unwrap<double>();
    }
  }
  if ((*changes_obj)["intensity"].type() == data::json::value::TYPE_NUMBER) {
    intensity = (float)(*changes_obj)["intensity"].unwrap<double>();
  }
  if ((*changes_obj)["range"].type() == data::json::value::TYPE_NUMBER) {
    range = (float)(*changes_obj)["range"].unwrap<double>();
  }
  if ((*changes_obj)["spot_angle_deg"].type() ==
      data::json::value::TYPE_NUMBER) {
    spot_angle_deg = (float)(*changes_obj)["spot_angle_deg"].unwrap<double>();
  }
  if ((*changes_obj)["area_id"].type() == data::json::value::TYPE_NUMBER) {
    area_id = (_size)(*changes_obj)["area_id"].unwrap<double>();
  }
  if ((*changes_obj)["active_globally"].type() ==
      data::json::value::TYPE_BOOLEAN) {
    active_globally = (*changes_obj)["active_globally"].unwrap<bool>();
  }
  if ((*changes_obj)["projection_mask"].type() ==
      data::json::value::TYPE_STRING) {
    projection_mask_name =
      (*changes_obj)["projection_mask"].unwrap<structs::string>();
  }
}

trigger::trigger()
  : data::component((uint32)data::component_type::COMP_TRIGGER)
{
}
trigger::trigger(const trigger& orig)
  : data::component(orig)
{
}
trigger::~trigger() {}

sound_ctl::sound_ctl()
  : data::component((uint32)data::component_type::COMP_SOUNDCTL)
{
}
sound_ctl::sound_ctl(const sound_ctl& orig)
  : data::component(orig)
{
}
sound_ctl::~sound_ctl() {}

sound_listener::sound_listener()
  : data::component((uint32)data::component_type::COMP_SOUNDLISTENER)
{
}
sound_listener::sound_listener(const sound_listener& orig)
  : data::component(orig)
{
}
sound_listener::~sound_listener() {}

} // namespace scene
