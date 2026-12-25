#include "./sun_light.h"
#include <engine/rend/gl_constants.h>

#include <cmath>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>

#include "../../game/game.h"
#include "../../geom/frustrum.h"
#include "../scene.h"
#include "./light_culling.h"
#include "./lightctl.h"
#include "../visual/effects/effects.h"

#include <engine/rend/helpers.h>

namespace scene {

int
sun_cascade_atlas_width()
{
  return SUN_CASCADE_TILE_SIZE * light::SUN_CASCADE_COUNT;
}

int
sun_cascade_atlas_height()
{
  return SUN_CASCADE_TILE_SIZE;
}

gl::texture*
create_sun_cascade_atlas(const structs::string& name)
{
  const int atlasW = sun_cascade_atlas_width();
  const int atlasH = sun_cascade_atlas_height();
  gl::texture::tex_params textpar_ = gl::texture::tex_params(
    rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::FILTER_NEAREST, rend::consts::FILTER_NEAREST);
  const rend::depth_format depth = rend::context()->shadow_depth_format();
  gl::texture* tex = new gl::texture(name.cstr(),
                                     atlasW,
                                     atlasH,
                                     rend::consts::DEPTH_COMPONENT,
                                     depth.internal,
                                     depth.type,
                                     textpar_);
  tex->configure_shadow_depth_sampler();
  return tex;
}

gl::texture*
create_sun_probe_shadow_tex(const structs::string& name)
{
  gl::texture::tex_params textpar_ = gl::texture::tex_params(
    rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::FILTER_NEAREST, rend::consts::FILTER_NEAREST);
  const rend::depth_format depth = rend::context()->shadow_depth_format();
  gl::texture* tex = new gl::texture(name.cstr(),
                                     SUN_CASCADE_TILE_SIZE,
                                     SUN_CASCADE_TILE_SIZE,
                                     rend::consts::DEPTH_COMPONENT,
                                     depth.internal,
                                     depth.type,
                                     textpar_);
  tex->configure_shadow_depth_sampler();
  return tex;
}

void
sun_cascade_viewport(int cascade, int& outX, int& outY, int& outW, int& outH)
{
  outW = SUN_CASCADE_TILE_SIZE;
  outH = SUN_CASCADE_TILE_SIZE;
  outX = cascade * SUN_CASCADE_TILE_SIZE;
  outY = 0;
}

void
compute_sun_cascade_splits(::scene::camera* viewCam,
                           float shadowDistance,
                           float outSplits[light::SUN_CASCADE_COUNT])
{
  const float nearZ = math::fmax(viewCam->znear, 0.1f);
  const float farZ = math::fmax(shadowDistance, nearZ + 1.0f);
  static const float kSplitBlend[light::SUN_CASCADE_COUNT] = {
    0.18f, 0.42f, 0.68f, 1.0f
  };
  const float lambda = 0.90f;
  float baseSplits[light::SUN_CASCADE_COUNT];
  for (int i = 0; i < light::SUN_CASCADE_COUNT; ++i) {
    const float p = kSplitBlend[i];
    const float logSplit = nearZ * math::powf(farZ / nearZ, p);
    const float uniSplit = nearZ + (farZ - nearZ) * p;
    baseSplits[i] = lambda * logSplit + (1.0f - lambda) * uniSplit;
  }

  static const float kCascade0RangeScale = 3.0f;
  outSplits[0] =
    nearZ + (baseSplits[0] - nearZ) * kCascade0RangeScale;
  outSplits[0] = math::fmin(outSplits[0], farZ);

  const float oldTail = farZ - baseSplits[0];
  const float newTail = farZ - outSplits[0];
  if (oldTail > 0.001f && newTail > 0.001f) {
    const float tailScale = newTail / oldTail;
    for (int i = 1; i < light::SUN_CASCADE_COUNT; ++i) {
      outSplits[i] =
        outSplits[0] + (baseSplits[i] - baseSplits[0]) * tailScale;
    }
  } else {
    for (int i = 1; i < light::SUN_CASCADE_COUNT; ++i) {
      outSplits[i] = farZ;
    }
  }
  outSplits[light::SUN_CASCADE_COUNT - 1] = farZ;
}

// the light's splits for the view: the game's when it set them (each at
// least a little past the one before), else worked out from its distance
static void
sun_cascade_splits_for_light(::scene::camera* viewCam, light* lght)
{
  compute_sun_cascade_splits(
    viewCam, sun_shadow_cast_distance(lght), lght->sun_cascade_splits);
  if (lght->sun_cascade_split_set[light::SUN_CASCADE_COUNT - 1] > 0.0f) {
    float last = math::fmax(viewCam->znear, 0.1f);
    for (int i = 0; i < light::SUN_CASCADE_COUNT; ++i) {
      last = math::fmax(lght->sun_cascade_split_set[i], last + 0.5f);
      lght->sun_cascade_splits[i] = last;
    }
  }
}

void
refresh_sun_cascade_splits_for_view(::scene::camera* viewCam, light* lght)
{
  if (viewCam == NULL || lght == NULL ||
      lght->kind != light::LIGHT_TYPE_SUN) {
    return;
  }
  sun_cascade_splits_for_light(viewCam, lght);
}

struct SunLightBasis
{
  math::vec3 right;
  math::vec3 up;
  math::vec3 forward;
};

static void
build_sun_light_basis(const math::vec3& sunDir, SunLightBasis& basis)
{
  basis.forward = sunDir.normal();
  basis.right = basis.forward.cross(cGLOBAL_VEC_UP);
  if (basis.right.length2() < 1e-6f) {
    basis.right = basis.forward.cross(cGLOBAL_VEC_SIDE);
  }
  basis.right = basis.right.normal();
  basis.up = basis.right.cross(basis.forward).normal();
}

static math::vec3
world_to_light_space(const SunLightBasis& basis, const math::vec3& worldPos)
{
  return math::vec3(basis.right.dot(worldPos),
                    basis.up.dot(worldPos),
                    basis.forward.dot(worldPos));
}

static math::vec3
light_space_to_world(const SunLightBasis& basis, const math::vec3& ls)
{
  return basis.right * ls.x + basis.up * ls.y + basis.forward * ls.z;
}

static void
build_view_frustum_slice_corners(::scene::camera* viewCam,
                                 float splitNear,
                                 float splitFar,
                                 math::vec3 outCorners[8]);

static void
get_frustum_minimum_bounding_sphere(::scene::camera* viewCam,
                                    float splitNear,
                                    float splitFar,
                                    math::vec3& outCenterWorld,
                                    float& outRadius)
{
  const float tanHalfFov = math::fast_tan(viewCam->fov * 0.5f * cDEG2RAD);
  const float aspect = math::fmax(viewCam->aspect, 0.01f);
  const float tanHalfFovX = tanHalfFov * aspect;

  const float xNear = tanHalfFovX * splitNear;
  const float yNear = tanHalfFov * splitNear;
  const float xFar = tanHalfFovX * splitFar;
  const float yFar = tanHalfFov * splitFar;

  const float frustumNearSq = xNear * xNear + yNear * yNear;
  const float frustumFarSq = xFar * xFar + yFar * yFar;

  float centerZ = (splitNear + splitFar) * 0.5f;
  if (std::fabs(frustumNearSq - frustumFarSq) > 1e-6f) {
    centerZ = (splitFar * frustumNearSq - splitNear * frustumFarSq) /
              (frustumNearSq - frustumFarSq);
  }

  const float dz = splitNear - centerZ;
  outRadius = math::sqrtf(xNear * xNear + dz * dz);

  viewCam->recompute_basis_vectors();
  const math::vec3 p = viewCam->pos();
  const math::vec3 d = viewCam->dir();
  outCenterWorld = p + d * centerZ;
}

static void
compute_cascade_light_aabb(::scene::camera* viewCam,
                           const SunLightBasis& basis,
                           float splitNear,
                           float splitFar,
                           math::vec3& outMinLS,
                           math::vec3& outMaxLS)
{
  math::vec3 minLS(FLT_MAX, FLT_MAX, FLT_MAX);
  math::vec3 maxLS(-FLT_MAX, -FLT_MAX, -FLT_MAX);

  math::vec3 sphereCenterWorld;
  float sphereRadius = 0.0f;
  get_frustum_minimum_bounding_sphere(
    viewCam, splitNear, splitFar, sphereCenterWorld, sphereRadius);

  const math::vec3 centerLS = world_to_light_space(basis, sphereCenterWorld);
  const math::vec3 radiusVec(sphereRadius, sphereRadius, sphereRadius);
  minLS = centerLS - radiusVec;
  maxLS = centerLS + radiusVec;

  math::vec3 extent = maxLS - minLS;
  math::vec3 center = (maxLS + minLS) * 0.5f;
  extent.x = math::fmax(extent.x, extent.y);
  extent.y = extent.x;

  const float shadowMapSize = (float)SUN_CASCADE_TILE_SIZE;
  const float fixedMargin = 0.5f;
  const float filterMargin = 2.0f;
  const float margin = fixedMargin + filterMargin;
  const float extension = margin * 2.0f;

  extent.x *= shadowMapSize / (shadowMapSize - extension);
  extent.y *= shadowMapSize / (shadowMapSize - extension);

  const float texelX = extent.x / shadowMapSize;
  const float texelY = extent.y / shadowMapSize;
  center.x = std::round(center.x / texelX) * texelX;
  center.y = std::round(center.y / texelY) * texelY;

  const float zExtension =
    math::fmin((margin / shadowMapSize) * 0.01f, 0.25f);
  extent.z *= 1.0f / (1.0f - zExtension * 2.0f);

  outMinLS = center - extent * 0.5f;
  outMaxLS = center + extent * 0.5f;
}

static void
build_cascade_matrix_from_light_aabb(::scene::camera* lightCam,
                                     const SunLightBasis& basis,
                                     const math::vec3& minLS,
                                     const math::vec3& maxLS,
                                     math::mat4& outProjView,
                                     bool square = true)
{
  float halfX = (maxLS.x - minLS.x) * 0.5f;
  float halfY = (maxLS.y - minLS.y) * 0.5f;
  float half = math::fmax(halfX, halfY);
  half = math::fmax(half, 0.5f);
  // square for the cascades (their texel snapping); else fitted to the box
  // on each axis (a low sun sees flat ground as a thin band)
  const float halfW = square ? half : math::fmax(halfX, 0.5f);
  const float halfH = square ? half : math::fmax(halfY, 0.5f);

  const float cx = (minLS.x + maxLS.x) * 0.5f;
  const float cy = (minLS.y + maxLS.y) * 0.5f;
  const float zMin = minLS.z;
  const float zMax = maxLS.z;
  const float zMid = (zMin + zMax) * 0.5f;
  const float zExtent = math::fmax(zMax - zMin, 1.0f);
  const float extraBack = math::fmax(half, 50.0f);

  const math::vec3 worldCenter = light_space_to_world(basis, math::vec3(cx, cy, zMid));
  const math::vec3 lightPos =
    worldCenter - basis.forward * (zExtent * 0.5f + extraBack);

  lightCam->lock_matrices(false);
  lightCam->projection_type = ::scene::camera::CAM_PROJ_ORTHO;
  lightCam->aspect = 1.0f;
  lightCam->set_pos(lightPos);
  lightCam->set_look_at(worldCenter);
  lightCam->recompute_basis_vectors();
  lightCam->recompute_view_mat4();

  const float znear = 0.1f;
  const float zfar = zExtent + extraBack * 2.0f;
  lightCam->znear = znear;
  lightCam->zfar = zfar;
  lightCam->ortho_half_w = halfW;
  lightCam->ortho_half_h = halfH;
  lightCam->set_ortho_projection_mat4(
    -halfW, halfW, -halfH, halfH, znear, zfar);

  outProjView = lightCam->get_projection_view_mat4();
}

static void
distribute_sun_cascade_matrices(::scene::camera* viewCam,
                                ::scene::camera* lightCam,
                                const math::vec3& sunDir,
                                const float splits[light::SUN_CASCADE_COUNT],
                                math::mat4 outProjView[light::SUN_CASCADE_COUNT],
                                math::vec3 outMinLS[light::SUN_CASCADE_COUNT],
                                math::vec3 outMaxLS[light::SUN_CASCADE_COUNT],
                                SunLightBasis* outBasis)
{
  if (viewCam == NULL || lightCam == NULL || sunDir.length2() < 1e-8f) {
    return;
  }

  SunLightBasis basis;
  build_sun_light_basis(sunDir, basis);
  if (outBasis != NULL) {
    *outBasis = basis;
  }

  for (int ci = 0; ci < light::SUN_CASCADE_COUNT; ++ci) {
    const float splitNear =
      (ci == 0) ? viewCam->znear : splits[ci - 1];
    const float splitFar = splits[ci];

    math::vec3 minLS;
    math::vec3 maxLS;
    compute_cascade_light_aabb(
      viewCam, basis, splitNear, splitFar, minLS, maxLS);

    if (outMinLS != NULL) {
      outMinLS[ci] = minLS;
    }
    if (outMaxLS != NULL) {
      outMaxLS[ci] = maxLS;
    }

    build_cascade_matrix_from_light_aabb(
      lightCam, basis, minLS, maxLS, outProjView[ci]);
  }
}

static void
save_sun_cascade_bake_state(light* lght,
                            const SunLightBasis& basis,
                            const math::vec3 minLS[light::SUN_CASCADE_COUNT],
                            const math::vec3 maxLS[light::SUN_CASCADE_COUNT])
{
  lght->sun_cascade_light_right = basis.right;
  lght->sun_cascade_light_up = basis.up;
  lght->sun_cascade_light_forward = basis.forward;
  for (int ci = 0; ci < light::SUN_CASCADE_COUNT; ++ci) {
    lght->sun_cascade_min_ls[ci] = minLS[ci];
    lght->sun_cascade_max_ls[ci] = maxLS[ci];
  }
  lght->sun_cascade_bake_valid = true;
}

static void
load_sun_cascade_bake_state(light* lght,
                            SunLightBasis& basis,
                            math::vec3 minLS[light::SUN_CASCADE_COUNT],
                            math::vec3 maxLS[light::SUN_CASCADE_COUNT])
{
  basis.right = lght->sun_cascade_light_right;
  basis.up = lght->sun_cascade_light_up;
  basis.forward = lght->sun_cascade_light_forward;
  for (int ci = 0; ci < light::SUN_CASCADE_COUNT; ++ci) {
    minLS[ci] = lght->sun_cascade_min_ls[ci];
    maxLS[ci] = lght->sun_cascade_max_ls[ci];
  }
}

void
refresh_sun_cascade_for_view(::scene::camera* viewCam,
                             light* lght,
                             const math::vec3& sunDir)
{
  if (viewCam == NULL || lght == NULL ||
      lght->kind != light::LIGHT_TYPE_SUN ||
      lght->projector_camera == NULL) {
    return;
  }
  refresh_sun_cascade_splits_for_view(viewCam, lght);
  distribute_sun_cascade_matrices(viewCam,
                                  lght->projector_camera,
                                  sunDir,
                                  lght->sun_cascade_splits,
                                  lght->sun_cascade_projview,
                                  NULL,
                                  NULL,
                                  NULL);
}

static void
build_view_frustum_slice_corners(::scene::camera* viewCam,
                                 float splitNear,
                                 float splitFar,
                                 math::vec3 outCorners[8])
{
  viewCam->recompute_basis_vectors();
  const math::vec3 r = viewCam->right();
  const math::vec3 u = viewCam->up();
  const math::vec3 d = viewCam->dir();
  const math::vec3 p = viewCam->pos();

  const float tanHalfFov = math::fast_tan(viewCam->fov * 0.5f * cDEG2RAD);
  const float aspect = math::fmax(viewCam->aspect, 0.01f);

  const float nh = splitNear * tanHalfFov;
  const float nw = nh * aspect;
  const float fh = splitFar * tanHalfFov;
  const float fw = fh * aspect;

  const math::vec3 nc = p + d * splitNear;
  const math::vec3 fc = p + d * splitFar;

  outCorners[0] = nc - r * nw - u * nh;
  outCorners[1] = nc + r * nw - u * nh;
  outCorners[2] = nc + r * nw + u * nh;
  outCorners[3] = nc - r * nw + u * nh;
  outCorners[4] = fc - r * fw - u * fh;
  outCorners[5] = fc + r * fw - u * fh;
  outCorners[6] = fc + r * fw + u * fh;
  outCorners[7] = fc - r * fw + u * fh;
}

static void
build_bounds_corners(const math::vec3& boundsMin,
                     const math::vec3& boundsMax,
                     math::vec3 outCorners[8])
{
  outCorners[0] = math::vec3(boundsMin.x, boundsMin.y, boundsMin.z);
  outCorners[1] = math::vec3(boundsMax.x, boundsMin.y, boundsMin.z);
  outCorners[2] = math::vec3(boundsMax.x, boundsMax.y, boundsMin.z);
  outCorners[3] = math::vec3(boundsMin.x, boundsMax.y, boundsMin.z);
  outCorners[4] = math::vec3(boundsMin.x, boundsMin.y, boundsMax.z);
  outCorners[5] = math::vec3(boundsMax.x, boundsMin.y, boundsMax.z);
  outCorners[6] = math::vec3(boundsMax.x, boundsMax.y, boundsMax.z);
  outCorners[7] = math::vec3(boundsMin.x, boundsMax.y, boundsMax.z);
}

static void
build_sun_shadow_matrix_from_corners(::scene::camera* lightCam,
                                     const math::vec3& sunDir,
                                     const math::vec3 corners[8],
                                     math::mat4& outProjView)
{
  math::vec3 worldCenter = cVEC_ZERO;
  for (int i = 0; i < 8; ++i) {
    worldCenter += corners[i];
  }
  worldCenter *= (1.0f / 8.0f);

  float radius = 0.0f;
  for (int i = 0; i < 8; ++i) {
    const float d = (corners[i] - worldCenter).length();
    if (d > radius) {
      radius = d;
    }
  }
  radius = math::fmax(radius, 1.0f);
  radius = (float)math::ceil(radius * 16.0f) / 16.0f;

  const math::vec3 sunD = sunDir.normal();
  math::vec3 lightRight = sunD.cross(cGLOBAL_VEC_UP);
  if (lightRight.length2() < 1e-6f) {
    lightRight = sunD.cross(cGLOBAL_VEC_SIDE);
  }
  lightRight = lightRight.normal();
  const math::vec3 lightUp = lightRight.cross(sunD).normal();

  const float texelSize = (2.0f * radius) / (float)SUN_CASCADE_TILE_SIZE;
  if (texelSize > 0.0f) {
    float cx = lightRight.dot(worldCenter);
    float cy = lightUp.dot(worldCenter);
    const float cz = sunD.dot(worldCenter);
    cx = std::floor(cx / texelSize) * texelSize;
    cy = std::floor(cy / texelSize) * texelSize;
    worldCenter = lightRight * cx + lightUp * cy + sunD * cz;
  }

  const float extraBack = math::fmax(radius, 50.0f);
  const float backDist = radius + extraBack;
  const math::vec3 lightPos = worldCenter - sunD * backDist;

  lightCam->lock_matrices(false);
  lightCam->projection_type = ::scene::camera::CAM_PROJ_ORTHO;
  lightCam->aspect = 1.0f;
  lightCam->set_pos(lightPos);
  lightCam->set_look_at(worldCenter);
  lightCam->recompute_basis_vectors();
  lightCam->recompute_view_mat4();

  const float znear = 0.1f;
  const float zfar = 2.0f * (radius + extraBack);

  lightCam->znear = znear;
  lightCam->zfar = zfar;
  lightCam->ortho_half_w = radius;
  lightCam->ortho_half_h = radius;
  lightCam->set_ortho_projection_mat4(
    -radius, radius, -radius, radius, znear, zfar);

  outProjView = lightCam->get_projection_view_mat4();
}

bool
bake_sun_bounds_probe_shadow(scene* scene,
                             light* lght,
                             const math::vec3& sunDirection,
                             const math::vec3& boundsMin,
                             const math::vec3& boundsMax,
                             gl::texture* depthTex,
                             gl::framebuffer* shadowFb,
                             math::mat4& outProjView,
                             float dt,
                             float t)
{
  if (scene == NULL || lght == NULL || shadowFb == NULL || depthTex == NULL ||
      lght->projector_camera == NULL) {
    return false;
  }
  if (sunDirection.length2() < 1e-8f) {
    return false;
  }

  ::scene::camera* sceneActiveCamera = scene->active_camera;
  ::scene::camera* lightCam = lght->projector_camera;

  math::vec3 corners[8];
  build_bounds_corners(boundsMin, boundsMax, corners);

  shadowFb->set_depthmap_texture(depthTex);
  begin_shadow_depth_pass();
  rend::context()->set_viewport(
    { 0, 0, (int)depthTex->width(), (int)depthTex->height() });
  rend::context()->clear_depth();

  build_sun_shadow_matrix_from_corners(
    lightCam, sunDirection, corners, outProjView);

  cull_drawables_for_shadow_pass(
    scene, lght, sceneActiveCamera, SHADOW_PASS_STATIC, false);
  prepare_shadow_caster_visibility(lght, SHADOW_PASS_STATIC);

  scene->active_camera = lightCam;
  scene->draw(dt, t, gl::shader_program::PROGRAM_SHADOWPASS);
  end_shadow_draw_filter();

  end_shadow_depth_pass();
  lightCam->lock_matrices(false);

  if (sceneActiveCamera != NULL) {
    scene->active_camera = sceneActiveCamera;
  }
  return true;
}

static gl::texture*
create_sun_world_map(const structs::string& name, int size)
{
  gl::texture::tex_params textpar_ = gl::texture::tex_params(
    rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::WRAP_CLAMP_TO_BORDER, rend::consts::FILTER_NEAREST, rend::consts::FILTER_NEAREST);
  const rend::depth_format depth = rend::context()->shadow_depth_format();
  gl::texture* tex = new gl::texture(name.cstr(),
                                     size,
                                     size,
                                     rend::consts::DEPTH_COMPONENT,
                                     depth.internal,
                                     depth.type,
                                     textpar_);
  tex->configure_shadow_depth_sampler();
  return tex;
}

bool
bake_sun_world_shadow(scene* scene,
                      light* lght,
                      const math::vec3& sunDirection,
                      gl::framebuffer* shadowFb,
                      float dt,
                      float t)
{
  if (scene == NULL || lght == NULL || shadowFb == NULL ||
      lght->projector_camera == NULL || !lght->sun_world_static ||
      lght->sun_world_size <= 0 || sunDirection.length2() < 1e-8f) {
    return false;
  }

  if (lght->sun_world_map == NULL ||
      (int)lght->sun_world_map->width() != lght->sun_world_size) {
    mSAFE_DELETE(lght->sun_world_map);
    lght->sun_world_map =
      create_sun_world_map("__sun_world_shadowmap", lght->sun_world_size);
  }

  ::scene::camera* sceneActiveCamera = scene->active_camera;
  ::scene::camera* lightCam = lght->projector_camera;

  // the bounds as a box in the light's space, fitted tight
  SunLightBasis basis;
  build_sun_light_basis(sunDirection, basis);
  math::vec3 corners[8];
  build_bounds_corners(lght->sun_world_min, lght->sun_world_max, corners);
  math::vec3 minLS = world_to_light_space(basis, corners[0]);
  math::vec3 maxLS = minLS;
  for (int i = 1; i < 8; ++i) {
    const math::vec3 p = world_to_light_space(basis, corners[i]);
    minLS = math::vec3(math::fmin(minLS.x, p.x), math::fmin(minLS.y, p.y), math::fmin(minLS.z, p.z));
    maxLS = math::vec3(math::fmax(maxLS.x, p.x), math::fmax(maxLS.y, p.y), math::fmax(maxLS.z, p.z));
  }
  math::mat4 projView;
  build_cascade_matrix_from_light_aabb(lightCam, basis, minLS, maxLS, projView, false);

  // only the billboards (trees): the scenery's meshes cast through the live
  // cascades, so each caster has one shadow, never a sharp and a coarse one
  shadowFb->set_depthmap_texture(lght->sun_world_map);
  begin_shadow_depth_pass();
  rend::context()->set_viewport({ 0, 0, lght->sun_world_size, lght->sun_world_size });
  rend::context()->clear_depth();

  begin_shadow_draw_filter(lght, SHADOW_PASS_STATIC, NULL);
  begin_sun_billboard_bake(sunDirection);
  scene->active_camera = lightCam;
  // both faces (which way a quad winds towards the sun varies)
  rend::context()->set_cull_face(false);
  ::scene::visual::effects::draw_billboards_for_sun_bake();
  apply_shadow_pass_cull_state();
  end_sun_billboard_bake();
  end_shadow_draw_filter();

  end_shadow_depth_pass();
  lightCam->lock_matrices(false);
  if (sceneActiveCamera != NULL) {
    scene->active_camera = sceneActiveCamera;
  }

  lght->sun_world_projview = projView;
  lght->sun_world_baked_dir = sunDirection;
  lght->sun_world_baked = true;
  lght->static_shadow_baked = true;
  lght->static_shadow_dirty = false;
  return true;
}

// Which casters a cascade needs. A pixel takes the first cascade it lies in, so
// one is only read for what the view has past the cascade before: a wedge about
// half as wide as the cascade's square. The planes stand on the wedge's outline as
// the sun sees it.
static void
sun_cascade_reach(::scene::camera* viewCam,
                  const math::mat4& projView,
                  const math::mat4* before, // (the cascade before it, NULL for the first)
                  shadow_reach& out)
{
  out.count = 0;
  if (viewCam == NULL || viewCam->projection_type != ::scene::camera::CAM_PROJ_PERSP) {
    return;
  }
  viewCam->recompute_basis_vectors();
  // (a little wider than the view)
  const float tanY = math::fast_tan(viewCam->fov * 0.5f * cDEG2RAD) * 1.03f;
  const float tanX = tanY * math::fmax(viewCam->aspect, 0.01f);
  const math::vec3 eye = viewCam->pos();
  math::vec3 rays[4]; // to the corners of the picture, 1 m ahead
  for (int i = 0; i < 4; ++i) {
    rays[i] = viewCam->dir() + viewCam->right() * (i & 1 ? tanX : -tanX) + viewCam->up() * (i & 2 ? tanY : -tanY);
  }

  // from where on the view leaves the cascade before: its outer part is blended
  // into this one (light.frag: SUN_CASCADE_TRANSITION_REGION, _PROJ_MARGIN)
  float nearest = 0.0f;
  if (before != NULL) {
    const math::mat4& m = *before;
    const float inner = 0.80f;
    const math::vec4 rows[3] = { math::vec4(m.e00, m.e01, m.e02, m.e03),
                                 math::vec4(m.e10, m.e11, m.e12, m.e13),
                                 math::vec4(m.e20, m.e21, m.e22, m.e23) };
    nearest = viewCam->zfar;
    for (int k = 0; k < 3; ++k) {
      const float at = rows[k].x * eye.x + rows[k].y * eye.y + rows[k].z * eye.z + rows[k].w;
      if (fabsf(at) >= inner) {
        nearest = 0.0f;
      }
      for (int i = 0; i < 4 && nearest > 0.0f; ++i) {
        const float step = rows[k].x * rays[i].x + rows[k].y * rays[i].y + rows[k].z * rays[i].z;
        if (fabsf(step) > 1e-9f) {
          nearest = math::fmin(nearest, ((step > 0.0f ? inner : -inner) - at) / step);
        }
      }
    }
  }

  // the wedge's corners in the cascade's square, and the outline round them
  const math::mat4& m = projView;
  math::vec2 corners[8];
  for (int i = 0; i < 8; ++i) {
    const math::vec3 p = eye + rays[i & 3] * (i < 4 ? nearest : viewCam->zfar);
    corners[i] = math::vec2(m.e00 * p.x + m.e01 * p.y + m.e02 * p.z + m.e03,
                            m.e10 * p.x + m.e11 * p.y + m.e12 * p.z + m.e13);
  }
  int start = 0;
  for (int i = 1; i < 8; ++i) {
    if (corners[i].x < corners[start].x ||
        (corners[i].x == corners[start].x && corners[i].y < corners[start].y)) {
      start = i;
    }
  }
  const float margin = 0.03f; // (the blur of the shadow's edge)
  int at = start;
  do {
    // the next one: all the others are to the left of the way to it
    int next = -1;
    for (int i = 0; i < 8; ++i) {
      const math::vec2 to(corners[i].x - corners[at].x, corners[i].y - corners[at].y);
      const float far = to.x * to.x + to.y * to.y;
      if (far < 1e-10f) {
        continue;
      }
      if (next >= 0) {
        const math::vec2 best(corners[next].x - corners[at].x, corners[next].y - corners[at].y);
        const float turn = best.x * to.y - best.y * to.x;
        if (turn > 0.0f || (turn == 0.0f && far <= best.x * best.x + best.y * best.y)) {
          continue;
        }
      }
      next = i;
    }
    if (next < 0 || out.count >= shadow_reach::PLANES_MAX) {
      out.count = 0; // (no outline: every caster is drawn)
      return;
    }
    const float ex = corners[next].x - corners[at].x, ey = corners[next].y - corners[at].y;
    const float length = math::sqrtf(ex * ex + ey * ey);
    const float nx = ey / length, ny = -ex / length;
    out.planes[out.count++] = math::vec4(nx * m.e00 + ny * m.e10,
                                         nx * m.e01 + ny * m.e11,
                                         nx * m.e02 + ny * m.e12,
                                         nx * (m.e03 - corners[at].x) + ny * (m.e13 - corners[at].y) - margin);
    at = next;
  } while (corners[at].x != corners[start].x || corners[at].y != corners[start].y);
  // (a ball's radius is measured with a normal 1 long)
  for (int i = 0; i < out.count; ++i) {
    math::vec4& p = out.planes[i];
    const float length = math::sqrtf(p.x * p.x + p.y * p.y + p.z * p.z);
    if (length < 1e-9f) {
      out.count = 0;
      return;
    }
    p = math::vec4(p.x / length, p.y / length, p.z / length, p.w / length);
  }
}

void
bake_sun_cascaded_shadow_map(scene* scene,
                             light* lght,
                             const math::vec3& sunDirection,
                             gl::texture* depthTex,
                             gl::framebuffer* shadowFb,
                             shadow_pass_type passType,
                             bool finalizeStatic,
                             float dt,
                             float t)
{
  if (scene == NULL || lght == NULL || shadowFb == NULL || depthTex == NULL ||
      scene->active_camera == NULL) {
    return;
  }

  ::scene::camera* sceneActiveCamera = scene->active_camera;
  ::scene::camera* lightCam = lght->projector_camera;
  if (lightCam == NULL) {
    return;
  }

  if (sunDirection.length2() < 1e-8f) {
    if (finalizeStatic) {
      lght->static_shadow_baked = false;
    }
    return;
  }

  if (finalizeStatic) {
    lght->static_shadow_baked = false;
  }

  math::vec3 cascadeMinLS[light::SUN_CASCADE_COUNT];
  math::vec3 cascadeMaxLS[light::SUN_CASCADE_COUNT];
  SunLightBasis cascadeBasis;

  // with a baked world map (the trees) the cascades are drawn live each
  // frame with every mesh caster, static and moving
  const bool worldMode = passType == SHADOW_PASS_DYNAMIC &&
                         lght->sun_world_static && lght->sun_world_baked;
  const shadow_pass_type livePass = worldMode ? SHADOW_PASS_ALL : passType;

  const bool reuseBakedCascades =
    !worldMode && passType == SHADOW_PASS_DYNAMIC &&
    lght->sun_cascade_bake_valid && lght->static_shadow_baked &&
    !lght->static_shadow_dirty;

  if (reuseBakedCascades) {
    load_sun_cascade_bake_state(lght, cascadeBasis, cascadeMinLS, cascadeMaxLS);
  } else {
    sun_cascade_splits_for_light(sceneActiveCamera, lght);

    math::mat4 cascadeProjView[light::SUN_CASCADE_COUNT];
    distribute_sun_cascade_matrices(sceneActiveCamera,
                                    lightCam,
                                    sunDirection,
                                    lght->sun_cascade_splits,
                                    cascadeProjView,
                                    cascadeMinLS,
                                    cascadeMaxLS,
                                    &cascadeBasis);
    save_sun_cascade_bake_state(
      lght, cascadeBasis, cascadeMinLS, cascadeMaxLS);
    for (int ci = 0; ci < light::SUN_CASCADE_COUNT; ++ci) {
      lght->sun_cascade_projview[ci] = cascadeProjView[ci];
    }
  }

  cull_drawables_for_shadow_pass(
    scene, lght, sceneActiveCamera, livePass, false);

  shadowFb->set_depthmap_texture(depthTex);

  begin_shadow_depth_pass();
  rend::context()->set_viewport(
    { 0, 0, (int)depthTex->width(), (int)depthTex->height() });
  rend::context()->clear_depth();

  prepare_shadow_caster_visibility(lght, livePass);
  scene->begin_shadow_order();

  for (int ci = 0; ci < light::SUN_CASCADE_COUNT; ++ci) {
    int vx = 0;
    int vy = 0;
    int vw = 0;
    int vh = 0;
    sun_cascade_viewport(ci, vx, vy, vw, vh);
    rend::context()->set_viewport({ vx, vy, vw, vh });

    math::mat4 cascadeProjView;
    build_cascade_matrix_from_light_aabb(lightCam,
                                       cascadeBasis,
                                       cascadeMinLS[ci],
                                       cascadeMaxLS[ci],
                                       cascadeProjView);
    lght->sun_cascade_projview[ci] = cascadeProjView;

    // only the casters inside this cascade's box
    geom::frustrum cascadeFrustum;
    cascadeFrustum.recomputePlanes(cascadeProjView);
    // (kept for other views when not drawn each frame: then all of them)
    shadow_reach reach;
    if (worldMode) {
      sun_cascade_reach(
        sceneActiveCamera, cascadeProjView, ci > 0 ? &lght->sun_cascade_projview[ci - 1] : NULL, reach);
    }
    prepare_shadow_caster_visibility_frustum(lght, livePass, cascadeFrustum, &reach);

    scene->active_camera = lightCam;
    scene->draw(dt, t, gl::shader_program::PROGRAM_SHADOWPASS);
  }

  scene->end_shadow_order();
  end_shadow_draw_filter();

  end_shadow_depth_pass();
  lightCam->lock_matrices(false);

  if (passType == SHADOW_PASS_DYNAMIC) {
    if (sceneActiveCamera != NULL) {
      scene->active_camera = sceneActiveCamera;
    }
  } else if (finalizeStatic) {
    lght->static_shadow_projview = lght->sun_cascade_projview[0];
    lght->static_shadow_baked = true;
    finish_static_shadow_draw(scene, lght, sceneActiveCamera);
  } else if (sceneActiveCamera != NULL) {
    scene->active_camera = sceneActiveCamera;
  }
}

void
bake_sun_cascaded_shadow(scene* scene,
                         light* lght,
                         const math::vec3& sunDirection,
                         gl::framebuffer* shadowFb,
                         float dt,
                         float t)
{
  if (lght == NULL || lght->shadowmap == NULL) {
    return;
  }
  bake_sun_cascaded_shadow_map(scene,
                               lght,
                               sunDirection,
                               lght->shadowmap,
                               shadowFb,
                               SHADOW_PASS_STATIC,
                               true,
                               dt,
                               t);
}

} // namespace scene
