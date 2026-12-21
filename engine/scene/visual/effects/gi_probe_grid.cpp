#include "./gi_probe_grid.h"
#include <engine/rend/gl_constants.h>

#include "../../../data/objects/object.h"
#include "../../../data/memstore/assets.h"
#include "../../../data/memstore/memstore.h"
#include "../../../game/game.h"
#include "../../../data/objects/og/og_instance.h"
#include "../../../game/og/og_helpers.h"
#include "../../../geom/collisions/colliders/collider.h"
#include "../../../geom/collisions/raycastres.h"
#include "../../../geom/transform.h"
#include "../../../geom/ray.h"
#include "../../../platf.h"
#include "../../../platf/abstrfile.h"
#include "../../../platf/functions.h"
#include "../../../res.h"
#include "platforms/gles/common/texture.h"
#include "platforms/gles/common/framebuffer.h"
#include "platforms/gles/common/shaders/shadercode.h"
#include "platforms/gles/common/shaders/shaderprogram.h"
#include "../../camera/camera.h"
#include "../../lights/light.h"
#include "../../lights/light_culling.h"
#include "../../lights/lightctl.h"
#include "../../lights/sun_light.h"
#include "../../scene.h"
#include "../../scenenode.h"
#include "../debug/functions.h"
#include "../core/material.h"
#include "../../../3rdparty/stb/stb_image.h"
#include "../../../macros.h"

#include <engine/rend/helpers.h>
#include <engine/rend/texture_3d.h>

#include <cmath>

namespace scene {
namespace visual {
namespace effects {

namespace {

static inline float
hash01(uint32 x)
{
  x = (x ^ 61u) ^ (x >> 16);
  x = x + (x << 3);
  x = x ^ (x >> 4);
  x = x * 0x27d4eb2du;
  x = x ^ (x >> 15);
  return (float)(x & 0x00ffffffu) / 16777216.0f;
}

static math::vec3
sample_cone_dir(const math::vec3& mainDir, uint32 seed, float halfAngleCos)
{
  float u1 = hash01(seed * 1664525u + 1013904223u);
  float u2 = hash01(seed * 22695477u + 1u);

  float cosTheta = (1.0f - u1) + u1 * halfAngleCos;
  float sinTheta =
    math::sqrtf(math::fmax(0.0f, 1.0f - cosTheta * cosTheta));
  float phi = u2 * 2.0f * cPI;

  math::vec3 localDir(math::fast_cos(phi) * sinTheta,
                      math::fast_sin(phi) * sinTheta,
                      cosTheta);

  math::vec3 up = (math::fabs(mainDir.z) < 0.999f) ? math::vec3(0.0f, 0.0f, 1.0f)
                                                   : math::vec3(1.0f, 0.0f, 0.0f);
  math::vec3 t = up.cross(mainDir).normal();
  math::vec3 b = mainDir.cross(t).normal();

  return (t * localDir.x + b * localDir.y + mainDir * localDir.z).normal();
}

static math::vec3
sky_contribution(const math::vec3& dir,
                 const math::vec3& skyColor,
                 const math::vec3& groundColor)
{
  float t = math::fmax(0.0f, dir.z * 0.5f + 0.5f);
  return groundColor * (1.0f - t) + skyColor * t;
}

static math::vec3
octahedron_to_dir(const math::vec2& oct)
{
  math::vec2 f(oct.x * 2.0f - 1.0f, oct.y * 2.0f - 1.0f);
  math::vec3 nn(f.x, f.y, 1.0f - math::fabs(f.x) - math::fabs(f.y));
  if (nn.z < 0.0f) {
    float ox = (1.0f - math::fabs(f.y)) * (f.x >= 0.0f ? 1.0f : -1.0f);
    float oy = (1.0f - math::fabs(f.x)) * (f.y >= 0.0f ? 1.0f : -1.0f);
    nn.x = ox;
    nn.y = oy;
    nn.z = -nn.z;
  }
  return nn.normal();
}

static math::vec3
oct_texel_dir(int ox, int oy, int octSize)
{
  float inv = 1.0f / (float)octSize;
  math::vec2 oct((ox + 0.5f) * inv, (oy + 0.5f) * inv);
  return octahedron_to_dir(oct);
}

static float
sh_basis(int coeff, const math::vec3& d)
{
  float x = d.x;
  float y = d.y;
  float z = d.z;
  switch (coeff) {
  case 0: return 0.282095f;
  case 1: return 0.488603f * y;
  case 2: return 0.488603f * z;
  case 3: return 0.488603f * x;
  case 4: return 1.092548f * x * y;
  case 5: return 1.092548f * y * z;
  case 6: return 0.315392f * (3.0f * z * z - 1.0f);
  case 7: return 1.092548f * x * z;
  default: return 0.546274f * (x * x - y * y);
  }
}

static float
sh_irradiance_band_scale(int coeff)
{
  if (coeff == 0) {
    return cPI;
  }
  if (coeff <= 3) {
    return 2.0f * cPI / 3.0f;
  }
  return cPI / 4.0f;
}

static _size
sh_cpu_index(int dimsX, int dimsY, int px, int py, int zLayer, int ch)
{
  return ((((_size)zLayer * (_size)dimsY + (_size)py) * (_size)dimsX +
           (_size)px) *
          4) +
         (_size)ch;
}

static _size
sh_cpu_index(int dimsX, int dimsY, int px, int py, int pz, int coeff, int ch)
{
  const int layer = pz * gi_probe_grid_ctl::SH_COEFF_COUNT + coeff;
  return sh_cpu_index(dimsX, dimsY, px, py, layer, ch);
}

static _size
sh_cpu_index_cascade(int dimsX,
                     int dimsY,
                     int zOffset,
                     int px,
                     int py,
                     int pz,
                     int coeff,
                     int ch)
{
  return sh_cpu_index(
    dimsX, dimsY, px, py, zOffset + pz * gi_probe_grid_ctl::SH_COEFF_COUNT + coeff, ch);
}

static void
write_sh_coeff(structs::list<float>& data,
               int dimsX,
               int dimsY,
               int px,
               int py,
               int pz,
               int coeff,
               const math::vec3& rgb)
{
  const _size base = sh_cpu_index(dimsX, dimsY, px, py, pz, coeff, 0);
  if (base + 3 >= data.size()) {
    return;
  }
  data[base + 0] = rgb.x;
  data[base + 1] = rgb.y;
  data[base + 2] = rgb.z;
  data[base + 3] = 1.0f;
}

} // namespace

bool gi_probe_grid_ctl::debug_show_only = false;

gi_probe_grid_ctl::gi_probe_grid_ctl()
  : data::component((uint32)data::component_type::COMP_GI_PROBE_GRID)
  , enabled(true)
  , bounds_min(-4.0f, -4.0f, -2.0f)
  , bounds_max(4.0f, 4.0f, 2.0f)
  , unit_half(4.0f, 4.0f, 2.0f)
  , voxel_scale(1.0f)
  , dims_x(8)
  , dims_y(8)
  , dims_z(4)
  , sky_color(0.55f, 0.70f, 0.90f)
  , ground_color(0.20f, 0.18f, 0.15f)
  , sky_intensity(0.12f)
  , energy_multiplier(0.55f)
  , far_sample_cells(3.0f)
  , reflection_mix(0.45f)
  , ssao_probe_mix(0.0f)
  , ao_radius(1.5f)
  , ao_intensity(2.0f)
  , ao_bias(0.05f)
  , ao_contrast(1.12f)
  , rays_per_corner(16)
  , use_sun(false)
  , max_trace_dist(60.0f)
  , bounce_iterations(2)
  , m_sh_tex(NULL)
  , m_baked(false)
  , m_registered(false)
  , m_baked_file_tried(false)
  , m_bake_pending(false)
  , m_bake_save_after(false)
{
}

gi_probe_grid_ctl::gi_probe_grid_ctl(const gi_probe_grid_ctl& orig)
  : data::component(orig)
  , enabled(orig.enabled)
  , bounds_min(orig.bounds_min)
  , bounds_max(orig.bounds_max)
  , unit_half(orig.unit_half)
  , voxel_scale(orig.voxel_scale)
  , dims_x(orig.dims_x)
  , dims_y(orig.dims_y)
  , dims_z(orig.dims_z)
  , sky_color(orig.sky_color)
  , ground_color(orig.ground_color)
  , sky_intensity(orig.sky_intensity)
  , energy_multiplier(orig.energy_multiplier)
  , far_sample_cells(orig.far_sample_cells)
  , reflection_mix(orig.reflection_mix)
  , ssao_probe_mix(orig.ssao_probe_mix)
  , ao_radius(orig.ao_radius)
  , ao_intensity(orig.ao_intensity)
  , ao_bias(orig.ao_bias)
  , ao_contrast(orig.ao_contrast)
  , rays_per_corner(orig.rays_per_corner)
  , use_sun(orig.use_sun)
  , max_trace_dist(orig.max_trace_dist)
  , bounce_iterations(orig.bounce_iterations)
  , m_sh_tex(NULL)
  , m_baked(false)
  , m_registered(false)
  , m_baked_file_tried(false)
  , m_bake_pending(false)
  , m_bake_save_after(false)
{
  ctx = NULL;
}

gi_probe_grid_ctl::~gi_probe_grid_ctl()
{
  uninit();
}

void
gi_probe_grid_ctl::init()
{
  if (dims_x < 1) dims_x = 1;
  if (dims_y < 1) dims_y = 1;
  if (dims_z < 1) dims_z = 1;
}

void
gi_probe_grid_ctl::uninit()
{
  if (m_registered && ctx != NULL) {
    ::scene::scene_node* node = ctx->scene_node().ref();
    if (node != NULL) {
      ::scene::scene* sceneRef = node->get_active_scene();
      if (sceneRef != NULL) {
        sceneRef->unregister_scene_probe_grid(this);
      }
    }
  }
  m_registered = false;
  release_gpu();
  m_sh_cpu.clear();
  m_baked = false;
}

void
gi_probe_grid_ctl::update(const float dt)
{
  (void)dt;
  paused_update();
}

void
gi_probe_grid_ctl::paused_update()
{
  if (ctx == NULL) {
    return;
  }
  ::scene::scene* sceneRef = NULL;
  ::scene::scene_node* node = ctx->scene_node().ref();
  if (node != NULL) {
    sceneRef = node->get_active_scene();
  }
  if (sceneRef == NULL) {
    sceneRef = ::scene::scene::active_scene;
    if (sceneRef != NULL && node != NULL) {
      node->set_active_scene(sceneRef);
    }
  }
  if (sceneRef != NULL && !m_registered) {
    sceneRef->register_scene_probe_grid(this);
    m_registered = true;
    load_baked_file();
  }
}

math::vec3
gi_probe_grid_ctl::world_bounds_min() const
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return bounds_min;
  }
  ctx->transform()->recompute_transform(false);
  return bounds_min + ctx->transform()->world().pos();
}

math::vec3
gi_probe_grid_ctl::world_bounds_max() const
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return bounds_max;
  }
  ctx->transform()->recompute_transform(false);
  return bounds_max + ctx->transform()->world().pos();
}

math::vec3
gi_probe_grid_ctl::world_cell_size() const
{
  math::vec3 e = bounds_max - bounds_min;
  return math::vec3(e.x / (float)math::fmax(1, dims_x),
                    e.y / (float)math::fmax(1, dims_y),
                    e.z / (float)math::fmax(1, dims_z));
}

void
gi_probe_grid_ctl::sync_layout_from_scale(const math::vec3& scale)
{
  const math::vec3 half(
    unit_half.x * math::fabsf(scale.x),
    unit_half.y * math::fabsf(scale.y),
    unit_half.z * math::fabsf(scale.z));
  bounds_min = -half;
  bounds_max = half;
  const float vs = math::fmax(voxel_scale, 0.05f);
  dims_x = math::fmax(1, (int)math::ceil((2.0f * half.x) / vs));
  dims_y = math::fmax(1, (int)math::ceil((2.0f * half.y) / vs));
  dims_z = math::fmax(1, (int)math::ceil((2.0f * half.z) / vs));
}

int
gi_probe_grid_ctl::level0_sh_tex_depth() const
{
  return dims_z * SH_COEFF_COUNT;
}

int
gi_probe_grid_ctl::radiance_cascade_count() const
{
  int m = dims_x;
  if (dims_y < m) {
    m = dims_y;
  }
  if (dims_z < m) {
    m = dims_z;
  }
  int count = 1;
  while (m > 1 && count < MAX_RADIANCE_CASCADES) {
    m >>= 1;
    ++count;
  }
  return count;
}

int
gi_probe_grid_ctl::cascade_dim(int cascade, int axis) const
{
  int d = dims_x;
  if (axis == 1) {
    d = dims_y;
  } else if (axis == 2) {
    d = dims_z;
  }
  return math::fmax(1, d >> cascade);
}

int
gi_probe_grid_ctl::cascade_z_offset(int cascade) const
{
  int off = 0;
  for (int c = 0; c < cascade; ++c) {
    off += cascade_dim(c, 2) * SH_COEFF_COUNT;
  }
  return off;
}

int
gi_probe_grid_ctl::sh_tex_depth() const
{
  const int cc = radiance_cascade_count();
  return cascade_z_offset(cc - 1) + cascade_dim(cc - 1, 2) * SH_COEFF_COUNT;
}

void
gi_probe_grid_ctl::release_gpu()
{
  delete m_sh_tex;
  m_sh_tex = NULL;
}

void
gi_probe_grid_ctl::clear_bake()
{
  release_gpu();
  m_sh_cpu.clear();
  m_baked = false;
}

bool
gi_probe_grid_ctl::ensure_sh_gpu()
{
  return ensure_sh_gpu(false);
}

bool
gi_probe_grid_ctl::ensure_sh_gpu(bool level0Only)
{
  const int W = sh_tex_width();
  const int H = sh_tex_height();
  const int D = level0Only ? level0_sh_tex_depth() : sh_tex_depth();
  if (W <= 0 || H <= 0 || D <= 0) {
    return false;
  }

  const _size required = (_size)W * (_size)H * (_size)D * 4;
  if ((_size)m_sh_cpu.size() != required) {
    m_sh_cpu.resize(required, 0.0f);
  }

  if (m_sh_tex == NULL) {
    rend::device_ifc* device = rend::device_ifc::instance();
    m_sh_tex = device != NULL ? device->create_texture_3d() : NULL;
  }
  if (m_sh_tex == NULL) {
    return false;
  }

  m_sh_tex->set_image((uint32)W, (uint32)H, (uint32)D, &m_sh_cpu[0]);
  return true;
}

bool
gi_probe_grid_ctl::ensure_gpu()
{
  return ensure_sh_gpu();
}

void
gi_probe_grid_ctl::bind_sh(unsigned int unit) const
{
  if (m_sh_tex != NULL) {
    m_sh_tex->bind(unit);
  }
}

void
gi_probe_grid_ctl::unbind(unsigned int unit)
{
  gl::texture::unbind(unit);
}

struct ShadowDepthCache
{
  ::scene::light* light;
  structs::list<float> depth;
  int w;
  int h;
  math::mat4 sun_projview;
  bool has_sun_projview;
};

static float
slope_scaled_bias_cpu(const math::vec3& N,
                      const math::vec3& L,
                      float minBias,
                      float maxBias)
{
  float ndl = math::fmax(0.0f, N.dot(L));
  ndl = math::fmin(ndl, 1.0f);
  float slope = math::sqrtf(math::fmax(0.0f, 1.0f - ndl * ndl)) /
                math::fmax(ndl, 0.1f);
  float bias = minBias + maxBias * slope;
  if (bias < minBias) bias = minBias;
  float maxB = maxBias * 2.0f;
  if (bias > maxB) bias = maxB;
  return bias;
}

static bool
read_shadow_depth(gl::texture* tex, ShadowDepthCache& out)
{
  if (tex == NULL) {
    return false;
  }
  out.w = (int)tex->width();
  out.h = (int)tex->height();
  if (out.w <= 0 || out.h <= 0) {
    return false;
  }
  const _size count = (_size)out.w * (_size)out.h;
  out.depth.resize(count, 1.0f);

  rend::device_ifc::instance()->finish();
  tex->read_depth_float(&out.depth[0], count);
  return true;
}

static float
shadow_depth_at(const ShadowDepthCache& cache, float u, float v)
{
  if (cache.w <= 0 || cache.h <= 0 || cache.depth.size() == 0) {
    return 1.0f;
  }
  u = math::fmax(0.0f, math::fmin(u, 1.0f));
  v = math::fmax(0.0f, math::fmin(v, 1.0f));
  int px = (int)(u * (float)cache.w);
  int py = (int)(v * (float)cache.h);
  if (px < 0) px = 0;
  if (py < 0) py = 0;
  if (px >= cache.w) px = cache.w - 1;
  if (py >= cache.h) py = cache.h - 1;
  return cache.depth[(_size)py * (_size)cache.w + (_size)px];
}

static float
shadow_compare(const ShadowDepthCache& cache,
               float u,
               float v,
               float currentDepth,
               float bias)
{
  float closest = shadow_depth_at(cache, u, v);
  return (currentDepth - bias > closest) ? 1.0f : 0.0f;
}

static float
sample_directional_shadow_cpu(const ShadowDepthCache& cache,
                              const math::mat4& projview,
                              const math::vec3& worldPos,
                              const math::vec3& lightDir,
                              const math::vec3& surfNormal,
                              float minBias,
                              float maxBias,
                              bool infiniteLight)
{
  math::vec4 lsp = projview * math::vec4(worldPos.x, worldPos.y, worldPos.z, 1.0f);
  if (math::fabs(lsp.w) < 1e-8f) {
    return infiniteLight ? 0.0f : 1.0f;
  }
  float invW = 1.0f / lsp.w;
  float ndcX = lsp.x * invW;
  float ndcY = lsp.y * invW;
  float ndcZ = lsp.z * invW;
  if (ndcX < -1.0f || ndcX > 1.0f || ndcY < -1.0f || ndcY > 1.0f ||
      ndcZ < -1.0f || ndcZ > 1.0f) {
    return infiniteLight ? 0.0f : 1.0f;
  }
  float u = ndcX * 0.5f + 0.5f;
  float v = ndcY * 0.5f + 0.5f;
  float curDepth = ndcZ * 0.5f + 0.5f;
  math::vec3 L = lightDir.normal();
  math::vec3 N = surfNormal.normal();
  float bias = slope_scaled_bias_cpu(N, L, minBias, maxBias);
  return shadow_compare(cache, u, v, curDepth, bias);
}

static int
select_omni_face(const math::vec3& dir)
{
  math::vec3 ad(math::fabs(dir.x), math::fabs(dir.y), math::fabs(dir.z));
  float ma = ad.x;
  int face = 0;
  if (ad.y > ma) {
    ma = ad.y;
    face = 2;
  }
  if (ad.z > ma) {
    ma = ad.z;
    face = 4;
  }
  if (face == 0) return dir.x > 0.0f ? 0 : 1;
  if (face == 2) return dir.y > 0.0f ? 2 : 3;
  return dir.z > 0.0f ? 4 : 5;
}

static float
sample_omni_shadow_cpu(const ShadowDepthCache& cache,
                       const math::vec3& worldPos,
                       const math::vec3& lightPos,
                       float lightRange,
                       const math::mat4 omniFaceProjview[6],
                       const math::vec3& lightDir,
                       const math::vec3& surfNormal)
{
  math::vec3 toFrag = worldPos - lightPos;
  float dist = toFrag.length();
  if (dist > lightRange || dist < 1e-4f) {
    return 0.0f;
  }
  math::vec3 dir = toFrag * (1.0f / dist);
  int face = select_omni_face(dir);
  math::vec4 lsp =
    omniFaceProjview[face] * math::vec4(worldPos.x, worldPos.y, worldPos.z, 1.0f);
  if (math::fabs(lsp.w) < 1e-8f) {
    return 0.0f;
  }
  float invW = 1.0f / lsp.w;
  float ndcX = lsp.x * invW;
  float ndcY = lsp.y * invW;
  float ndcZ = lsp.z * invW;
  if (ndcX < -1.0f || ndcX > 1.0f || ndcY < -1.0f || ndcY > 1.0f ||
      ndcZ < -1.0f || ndcZ > 1.0f) {
    return 0.0f;
  }
  const float ccF = 6.0f;
  float u = (float(face) + (ndcX * 0.5f + 0.5f)) / ccF;
  float v = ndcY * 0.5f + 0.5f;
  float curDepth = ndcZ * 0.5f + 0.5f;
  math::vec3 L = lightDir.normal();
  math::vec3 N = surfNormal.normal();
  float bias = slope_scaled_bias_cpu(N, L, 3e-5f, 3e-4f);
  return shadow_compare(cache, u, v, curDepth, bias);
}

static float
sample_sun_cascade_at_cpu(const ShadowDepthCache& cache,
                          int ci,
                          const math::vec3& worldPos,
                          const math::vec3& lightDir,
                          const math::vec3& surfNormal,
                          ::scene::light* sunLight,
                          int cc)
{
  if (sunLight == NULL) {
    return 0.0f;
  }
  if (ci < 0) {
    ci = 0;
  }
  if (ci >= cc) {
    ci = cc - 1;
  }

  math::mat4 cascadePv = sunLight->sun_cascade_projview[ci];
  math::vec4 lsp = cascadePv * math::vec4(worldPos.x, worldPos.y, worldPos.z, 1.0f);
  if (math::fabs(lsp.w) < 1e-8f) {
    return 0.0f;
  }
  float invW = 1.0f / lsp.w;
  float ndcX = math::fmax(-0.995f, math::fmin(lsp.x * invW, 0.995f));
  float ndcY = math::fmax(-0.995f, math::fmin(lsp.y * invW, 0.995f));
  float ndcZ = math::fmax(-0.995f, math::fmin(lsp.z * invW, 0.995f));
  const float ccF = (float)cc;
  float u = ((float)ci + (ndcX * 0.5f + 0.5f)) / ccF;
  float v = ndcY * 0.5f + 0.5f;
  float curDepth = ndcZ * 0.5f + 0.5f;
  math::vec3 L = lightDir.normal();
  math::vec3 N = surfNormal.normal();
  static const float cascadeBaseBias[4] = { 0.00015f, 0.00035f, 0.00080f, 0.00160f };
  int bci = ci;
  if (bci < 0) bci = 0;
  if (bci > 3) bci = 3;
  float bb = cascadeBaseBias[bci];
  float bias = slope_scaled_bias_cpu(N, L, bb, bb * 3.0f);
  return shadow_compare(cache, u, v, curDepth, bias);
}

static gl::texture*
probe_bake_sun_shadow_tex()
{
  static gl::texture* tex = NULL;
  if (tex == NULL) {
    tex = ::scene::create_sun_probe_shadow_tex("__gi_probe_sun_shadow");
    if (game_instance != NULL && game_instance->assets != NULL) {
      game_instance->assets->add_texture("__gi_probe_sun_shadow", tex);
    }
  }
  return tex;
}

static float
sample_probe_sun_shadow_cpu(const ShadowDepthCache& cache,
                            const math::vec3& worldPos,
                            const math::vec3& lightDir,
                            const math::vec3& surfNormal,
                            ::scene::light* sunLight)
{
  if (cache.has_sun_projview) {
    return sample_directional_shadow_cpu(cache,
                                         cache.sun_projview,
                                         worldPos,
                                         lightDir,
                                         surfNormal,
                                         6e-5f,
                                         1.8e-4f,
                                         false);
  }
  if (sunLight == NULL) {
    return 0.0f;
  }
  const int cc = math::fmax(1, ::scene::light::SUN_CASCADE_COUNT);
  return sample_sun_cascade_at_cpu(
    cache, 0, worldPos, lightDir, surfNormal, sunLight, cc);
}

static void
prepare_bake_light_ctl(::scene::light_ctl* lctl)
{
  if (lctl == NULL) {
    return;
  }
  lctl->ensure_scene_connected();
  lctl->prepare_light_for_shadow_bake();
  lctl->sync_projector_camera_for_bake();
}

static void
sync_scene_lights_for_bake(::scene::scene* sceneRef)
{
  if (sceneRef == NULL) {
    return;
  }
  for (int li = 0; li < sceneRef->lights.size(); ++li) {
    ::scene::light* lght = sceneRef->lights[li];
    if (lght == NULL || lght->owner == NULL) {
      continue;
    }
    ::scene::light_ctl* lctl = lght->owner->light_ctl().ref();
    if (lctl == NULL || !lctl->enabled) {
      continue;
    }
    prepare_bake_light_ctl(lctl);
  }
}

static void
bake_probe_light_shadow_maps(::scene::scene* sceneRef,
                             float dt,
                             float t,
                             structs::list<ShadowDepthCache>* outCaches,
                             const math::vec3& wMin,
                             const math::vec3& wMax)
{
  deferred_render_ctx* graphics = as_deferred_render_ctx(
    game_instance != NULL ? game_instance->graphics : NULL);
  if (sceneRef == NULL || graphics == NULL || graphics->fb_shadow == NULL) {
    return;
  }

  gl::framebuffer* shadowFb = graphics->fb_shadow;
  shadowFb->bind();
  rend::context()->set_cull_face(false);

  for (int li = 0; li < sceneRef->lights.size(); ++li) {
    ::scene::light* lght = sceneRef->lights[li];
    if (lght == NULL || !lght->enabled || !lght->cast_shadows ||
        lght->projector_camera == NULL || lght->shadowmap == NULL) {
      continue;
    }

    ::scene::light_ctl* lctl = NULL;
    if (lght->owner != NULL) {
      lctl = lght->owner->light_ctl().ref();
    }
    if (lctl != NULL && !lctl->prepare_light_for_shadow_bake()) {
      continue;
    }
    lght = (lctl != NULL) ? lctl->light() : lght;
    if (lght == NULL || lght->shadowmap == NULL) {
      continue;
    }
    if (lctl != NULL) {
      lctl->sync_projector_camera_for_bake();
    }

    ::scene::cull_light_casters(sceneRef, lght);
    ::scene::cull_colliderless_light_casters(sceneRef, lght);
    ::scene::refresh_light_caster_armatures(lght);
    ::scene::update_light_caster_invalidation(lght);

    if (lght->kind == ::scene::light::LIGHT_TYPE_OMNI) {
      ::scene::bake_omni_static_shadow(sceneRef, lght, shadowFb, dt, t);
      lght->omni_shadow_baked = true;
      lght->static_shadow_baked = true;
    } else if (lght->kind == ::scene::light::LIGHT_TYPE_SUN) {
      math::vec3 sunDir = cGLOBAL_VEC_FORWARD;
      if (lght->owner != NULL) {
        ::scene::light_ctl* sunLctl = lght->owner->light_ctl().ref();
        if (sunLctl != NULL) {
          sunDir = sunLctl->world_light_dir();
        }
      }

      gl::texture* probeSunTex = probe_bake_sun_shadow_tex();
      ShadowDepthCache entry;
      entry.light = lght;
      entry.w = 0;
      entry.h = 0;
      entry.has_sun_projview = false;
      if (probeSunTex != NULL &&
          ::scene::bake_sun_bounds_probe_shadow(sceneRef,
                                              lght,
                                              sunDir,
                                              wMin,
                                              wMax,
                                              probeSunTex,
                                              shadowFb,
                                              entry.sun_projview,
                                              dt,
                                              t)) {
        entry.has_sun_projview = true;
        if (outCaches != NULL && read_shadow_depth(probeSunTex, entry)) {
          outCaches->push_back(entry);
        }
      }
      continue;
    } else {
      ::scene::bake_spot_static_shadow(sceneRef, lght, shadowFb, dt, t);
      lght->static_shadow_baked = true;
    }
    lght->static_shadow_dirty = false;

    ShadowDepthCache entry;
    entry.light = lght;
    entry.w = 0;
    entry.h = 0;
    entry.has_sun_projview = false;
    if (outCaches != NULL && read_shadow_depth(lght->shadowmap, entry)) {
      outCaches->push_back(entry);
    }
  }

  ::scene::restore_shadow_framebuffer();
  shadowFb->unbind();
}

static ShadowDepthCache*
find_shadow_cache(structs::list<ShadowDepthCache>& caches,
                  ::scene::light* lght)
{
  for (int i = 0; i < caches.size(); ++i) {
    if (caches[i].light == lght) {
      return &caches[i];
    }
  }
  return NULL;
}

static bool
probe_in_shadow_frustum(::scene::light* lght, const math::vec3& probePos)
{
  if (lght == NULL) {
    return false;
  }
  if (lght->kind == ::scene::light::LIGHT_TYPE_OMNI ||
      lght->kind == ::scene::light::LIGHT_TYPE_SUN) {
    return true;
  }
  math::vec4 lsp =
    lght->static_shadow_projview *
    math::vec4(probePos.x, probePos.y, probePos.z, 1.0f);
  if (math::fabs(lsp.w) < 1e-8f) {
    return false;
  }
  float invW = 1.0f / lsp.w;
  float x = lsp.x * invW;
  float y = lsp.y * invW;
  float z = lsp.z * invW;
  return x >= -1.0f && x <= 1.0f && y >= -1.0f && y <= 1.0f &&
         z >= -1.0f && z <= 1.0f;
}

static float
light_shadow_at_probe(::scene::light* lght,
                      const ShadowDepthCache* cache,
                      const math::vec3& worldPos,
                      const math::vec3& toLight,
                      const math::vec3& surfNormal,
                      const math::mat4& viewMat);

struct GiBakeSun
{
  bool enabled;
  bool cast_shadows;
  math::vec3 direction;
  math::vec3 color;
  float intensity;
};

struct GiBakeContext
{
  ::scene::scene* sceneRef;
  GiBakeSun sun;
  math::vec3 sunLightDir;
  ::scene::light* sunLight;
  ShadowDepthCache* sunShadowCache;
  math::mat4 viewMat;
  structs::list<data::game_object*>* bakeLightObjs;
  structs::list<ShadowDepthCache>* shadowCaches;
};

struct CpuTexImage
{
  int w;
  int h;
  int comp;
  uint8* pixels;
};

static structs::hashmap<structs::string, CpuTexImage> g_bakeTexCache;

static void
clear_bake_tex_cache()
{
  for (int i = 0; i < g_bakeTexCache.size(); ++i) {
    mSAFE_DELETE_ARR(g_bakeTexCache.values()[i].pixels);
  }
  g_bakeTexCache.clear();
}

static geom::collider*
resolve_ray_collider(geom::collider* coll, geom::collider* mcoll)
{
  geom::collider* c = (mcoll != NULL) ? mcoll : coll;
  while (c != NULL && c->type() == geom::collider::TYPE_PROXY) {
    geom::proxy_collider* proxy = mDYN_CAST(geom::proxy_collider*, c);
    if (proxy == NULL) {
      break;
    }
    c = proxy->original();
  }
  return c;
}

static math::vec3
hsv_to_rgb(float h, float s, float v)
{
  float c = v * s;
  float hp = h * 6.0f;
  const float hpMod = hp - std::floor(hp * 0.5f) * 2.0f;
  float x = c * (1.0f - math::fabs(hpMod));
  float m = v - c;
  math::vec3 rgb(0.0f, 0.0f, 0.0f);
  if (hp < 1.0f) {
    rgb = math::vec3(c, x, 0.0f);
  } else if (hp < 2.0f) {
    rgb = math::vec3(x, c, 0.0f);
  } else if (hp < 3.0f) {
    rgb = math::vec3(0.0f, c, x);
  } else if (hp < 4.0f) {
    rgb = math::vec3(0.0f, x, c);
  } else if (hp < 5.0f) {
    rgb = math::vec3(x, 0.0f, c);
  } else {
    rgb = math::vec3(c, 0.0f, x);
  }
  return rgb + math::vec3(m, m, m);
}

static math::vec3
object_tint_albedo(data::game_object* obj)
{
  if (obj == NULL) {
    return math::vec3(0.55f, 0.55f, 0.55f);
  }
  const uintptr_t id = (uintptr_t)obj;
  const float h = hash01((uint32)id);
  const float s = 0.22f + 0.45f * hash01((uint32)(id * 7u + 1u));
  const float v = 0.42f + 0.38f * hash01((uint32)(id * 13u + 3u));
  return hsv_to_rgb(h, s, v);
}

static const CpuTexImage*
load_cpu_texture(data::texture_ref texRef)
{
  if (texRef.store == NULL || texRef.resid == cNPOS) {
    return NULL;
  }
  data::asset<gl::texture>* texAsset = texRef.store->textures.values()[texRef.resid];
  if (texAsset == NULL) {
    return NULL;
  }
  const structs::string& path = texAsset->disk_path();
  if (path.is_empty()) {
    return NULL;
  }

  const _size cacheIdx = g_bakeTexCache.find_index(path);
  if (cacheIdx != cNPOS) {
    return &g_bakeTexCache.values()[cacheIdx];
  }

  int w = 0;
  int h = 0;
  int comp = 0;
  uint8* pixels =
    stbi_load(path.cstr(), &w, &h, &comp, STBI_rgb);
  if (pixels == NULL || w <= 0 || h <= 0) {
    return NULL;
  }

  CpuTexImage img;
  img.w = w;
  img.h = h;
  img.comp = 3;
  img.pixels = pixels;
  g_bakeTexCache.set(path, img);
  return &g_bakeTexCache.values()[g_bakeTexCache.find_index(path)];
}

static math::vec3
sample_cpu_texture(const CpuTexImage* img, float u, float v)
{
  if (img == NULL || img->pixels == NULL || img->w <= 0 || img->h <= 0) {
    return math::vec3(-1.0f, -1.0f, -1.0f);
  }
  u = u - std::floor(u);
  v = v - std::floor(v);
  const int x =
    (int)std::fmin(u * (float)img->w, (float)(img->w - 1));
  const int y =
    (int)std::fmin(v * (float)img->h, (float)(img->h - 1));
  const int idx = (y * img->w + x) * img->comp;
  return math::vec3((float)img->pixels[idx + 0] / 255.0f,
                    (float)img->pixels[idx + 1] / 255.0f,
                    (float)img->pixels[idx + 2] / 255.0f);
}

// The colour where a ray hit: from the texture, else from the colours of the
// mesh, else from the object's material.
static math::vec3
surface_albedo(const geom::raycast_res& res, const math::vec3& hitPos)
{
  geom::collider* original = resolve_ray_collider(res.coll, res.mcoll);
  data::game_object* obj = res.coll != NULL ? res.coll->ctx : NULL;
  if (obj == NULL && original != NULL) {
    obj = original->ctx;
  }
  if (obj == NULL) {
    return math::vec3(0.55f, 0.55f, 0.55f);
  }

  ::scene::visual::mesh_instance* minst =
    mDYN_CAST(::scene::visual::mesh_instance*, obj->drawable_inst().ref());
  ::scene::visual::mesh* mesh = minst != NULL ? minst->get_mesh() : NULL;
  uint32 at[3];
  int slot;
  // (the triangle is one of this mesh only if its collider was hit)
  if (mesh == NULL || mesh->bake_get_collider() != original ||
      !mesh->meshdata.find_triangle(res.triangle, at, slot)) {
    return object_tint_albedo(obj);
  }

  const ::scene::visual::mesh_data& md = mesh->meshdata;
  const math::basis& bas = res.coll->basis;
  const geom::triangle shape(bas * md.positions[at[0]],
                             bas * md.positions[at[1]],
                             bas * md.positions[at[2]]);
  float w[3];
  if (!shape.barycentric(hitPos, w[0], w[1], w[2])) {
    return object_tint_albedo(obj);
  }

  if (md.uvs.size() > 0 && slot < (int)md.default_mat_refs.size()) {
    const structs::list<math::vec2>& uvs = md.uvs[0];
    const math::vec2 uv =
      uvs[at[0]] * w[0] + uvs[at[1]] * w[1] + uvs[at[2]] * w[2];
    ::scene::visual::material* mat = md.default_mat_refs[slot].as_material();
    const _size texIdx =
      mat != NULL ? mat->vars.uniforms_texmap.find_index("texture0") : cNPOS;
    if (texIdx != cNPOS) {
      data::texture_ref texRef =
        mat->vars.uniforms_texmap.values()[texIdx].first.first;
      const math::vec3 color =
        sample_cpu_texture(load_cpu_texture(texRef), uv.x, 1.0f - uv.y);
      if (color.x >= 0.0f) {
        return color;
      }
    }
  }

  if (md.colors.size() > 0 && md.colors[0].size() > 0) {
    const structs::list<math::vec4>& colors = md.colors[0];
    const math::vec4 color =
      colors[at[0]] * w[0] + colors[at[1]] * w[1] + colors[at[2]] * w[2];
    if (color.xyz().length2() > 1e-6f) {
      return color.xyz();
    }
  }
  return object_tint_albedo(obj);
}

static math::vec3
evaluate_sun_direct(const GiBakeContext& bakeCtx,
                    const math::vec3& pos,
                    const math::vec3& normal)
{
  if (!bakeCtx.sun.enabled || bakeCtx.sun.intensity <= 0.0f) {
    return math::vec3(0.0f, 0.0f, 0.0f);
  }
  float ndl = math::fmax(0.0f, normal.dot(bakeCtx.sunLightDir));
  if (ndl <= 0.0f) {
    return math::vec3(0.0f, 0.0f, 0.0f);
  }
  float shadow = 0.0f;
  if (bakeCtx.sunLight != NULL && bakeCtx.sunLight->cast_shadows &&
      bakeCtx.sunShadowCache != NULL &&
      bakeCtx.sunShadowCache->depth.size() > 0) {
    shadow = light_shadow_at_probe(bakeCtx.sunLight,
                                   bakeCtx.sunShadowCache,
                                   pos,
                                   bakeCtx.sunLightDir,
                                   normal,
                                   bakeCtx.viewMat);
  }
  float lit = 1.0f - shadow;
  if (lit <= 0.0f) {
    return math::vec3(0.0f, 0.0f, 0.0f);
  }
  math::vec3 sunCol =
    math::vec3(bakeCtx.sun.color.x, bakeCtx.sun.color.y, bakeCtx.sun.color.z) *
    (bakeCtx.sun.intensity * lit * ndl);
  return sunCol;
}

static math::vec3
evaluate_local_lights_direct(const GiBakeContext& bakeCtx,
                             const math::vec3& pos,
                             const math::vec3& normal)
{
  math::vec3 acc(0.0f, 0.0f, 0.0f);
  if (bakeCtx.sceneRef == NULL || bakeCtx.bakeLightObjs == NULL ||
      bakeCtx.shadowCaches == NULL) {
    return acc;
  }

  for (int li = 0; li < bakeCtx.bakeLightObjs->size(); ++li) {
    data::game_object* lightObj = (*bakeCtx.bakeLightObjs)[li];
    if (lightObj == NULL) {
      continue;
    }
    ::scene::light_ctl* lctl = lightObj->light_ctl().ref();
    ::scene::light* lght = (lctl != NULL) ? lctl->light() : NULL;
    if (lght == NULL || lght->kind == ::scene::light::LIGHT_TYPE_SUN) {
      continue;
    }
    if (lctl != NULL && !lctl->enabled) {
      continue;
    }
    if (lctl == NULL && !lght->enabled) {
      continue;
    }
    if (lctl != NULL) {
      lctl->sync_projector_camera_for_bake();
    }
    if (lght->projector_camera == NULL) {
      continue;
    }

    float power = (lctl != NULL) ? lctl->intensity : lght->light_color_power.w;
    if (power <= 0.0f || lght->range <= 0.0f) {
      continue;
    }

    math::vec3 lightPos = lght->projector_camera->pos();
    if (lightObj->transform().ref() != NULL) {
      lightObj->transform()->recompute_transform(false);
      lightPos = lightObj->transform()->world().pos();
    }
    math::vec3 lightDelta = lightPos - pos;
    float ldist = lightDelta.length();
    if (ldist <= 1e-4f || ldist >= lght->range) {
      continue;
    }
    math::vec3 toLight = lightDelta * (1.0f / ldist);
    float ndl = math::fmax(0.0f, normal.dot(toLight));
    if (ndl <= 0.0f) {
      continue;
    }

    float distNorm = ldist / lght->range;
    float distAtten = 1.0f - distNorm * distNorm;
    if (distAtten <= 0.0f) {
      continue;
    }

    float spotFactor = 1.0f;
    if (lght->kind == ::scene::light::LIGHT_TYPE_PROJ_CONE) {
      lght->projector_camera->recompute_basis_vectors();
      math::vec3 spotDir = lght->projector_camera->dir().normal();
      float cosAngle = (-toLight).dot(spotDir);
      float cosHalf =
        math::fast_cos(lght->spot_angle_deg * cDEG2RAD * 0.5f);
      spotFactor =
        (cosAngle - cosHalf) / math::fmax(1e-4f, 1.0f - cosHalf);
      if (spotFactor <= 0.0f) {
        continue;
      }
      if (spotFactor > 1.0f) {
        spotFactor = 1.0f;
      }
    }

    ShadowDepthCache* lCache =
      find_shadow_cache(*bakeCtx.shadowCaches, lght);
    float shadow = 0.0f;
    if (lght->cast_shadows && lCache != NULL && lCache->depth.size() > 0) {
      shadow = light_shadow_at_probe(
        lght, lCache, pos, toLight, normal, bakeCtx.viewMat);
    }
    float lit = 1.0f - shadow;
    if (lit <= 0.0f) {
      continue;
    }

    math::vec3 col = (lctl != NULL)
                       ? lctl->color
                       : math::vec3(lght->light_color_power.x,
                                    lght->light_color_power.y,
                                    lght->light_color_power.z);
    acc = acc + col * (power * distAtten * spotFactor * lit * ndl);
  }
  return acc;
}

static math::vec3
evaluate_direct_at_point(const GiBakeContext& bakeCtx,
                         const math::vec3& pos,
                         const math::vec3& normal)
{
  return evaluate_sun_direct(bakeCtx, pos, normal) +
         evaluate_local_lights_direct(bakeCtx, pos, normal);
}

static math::vec3
evaluate_light_irradiance(const GiBakeContext& bakeCtx,
                          const math::vec3& pos,
                          const math::vec3& normal)
{
  return evaluate_sun_direct(bakeCtx, pos, normal) +
         evaluate_local_lights_direct(bakeCtx, pos, normal);
}

static void
accumulate_probe_light_sh(const GiBakeContext& bakeCtx,
                            const math::vec3& probePos,
                            math::vec3 shAcc[gi_probe_grid_ctl::SH_COEFF_COUNT])
{
  if (bakeCtx.sun.enabled && bakeCtx.sun.intensity > 0.0f) {
    float shadow = 0.0f;
    if (bakeCtx.sunLight != NULL && bakeCtx.sunLight->cast_shadows &&
        bakeCtx.sunShadowCache != NULL &&
        bakeCtx.sunShadowCache->depth.size() > 0) {
      shadow = light_shadow_at_probe(bakeCtx.sunLight,
                                     bakeCtx.sunShadowCache,
                                     probePos,
                                     bakeCtx.sunLightDir,
                                     bakeCtx.sunLightDir,
                                     bakeCtx.viewMat);
    }
    math::vec3 lit =
      math::vec3(bakeCtx.sun.color.x, bakeCtx.sun.color.y, bakeCtx.sun.color.z) *
      (bakeCtx.sun.intensity * (1.0f - shadow));
    for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
      shAcc[c] = shAcc[c] + lit * sh_basis(c, bakeCtx.sunLightDir);
    }
  }

  if (bakeCtx.bakeLightObjs == NULL || bakeCtx.shadowCaches == NULL) {
    return;
  }

  for (int li = 0; li < bakeCtx.bakeLightObjs->size(); ++li) {
    data::game_object* lightObj = (*bakeCtx.bakeLightObjs)[li];
    if (lightObj == NULL) {
      continue;
    }
    ::scene::light_ctl* lctl = lightObj->light_ctl().ref();
    ::scene::light* lght = (lctl != NULL) ? lctl->light() : NULL;
    if (lght == NULL || !lght->enabled ||
        lght->kind == ::scene::light::LIGHT_TYPE_SUN) {
      continue;
    }
    if (lctl != NULL) {
      lctl->sync_projector_camera_for_bake();
    }
    if (lght->projector_camera == NULL || lght->range <= 0.0f) {
      continue;
    }

    float power =
      (lctl != NULL) ? lctl->intensity : lght->light_color_power.w;
    if (power <= 0.0f) {
      continue;
    }

    math::vec3 lightPos = lght->projector_camera->pos();
    if (lightObj->transform().ref() != NULL) {
      lightObj->transform()->recompute_transform(false);
      lightPos = lightObj->transform()->world().pos();
    }
    math::vec3 lightDelta = lightPos - probePos;
    float ldist = lightDelta.length();
    if (ldist <= 1e-4f || ldist >= lght->range) {
      continue;
    }
    math::vec3 toLight = lightDelta * (1.0f / ldist);

    float distNorm = ldist / lght->range;
    float distAtten = 1.0f - distNorm * distNorm;
    if (distAtten <= 0.0f) {
      continue;
    }

    float spotFactor = 1.0f;
    if (lght->kind == ::scene::light::LIGHT_TYPE_PROJ_CONE) {
      lght->projector_camera->recompute_basis_vectors();
      math::vec3 spotDir = lght->projector_camera->dir().normal();
      float cosAngle = (-toLight).dot(spotDir);
      float cosHalf =
        math::fast_cos(lght->spot_angle_deg * cDEG2RAD * 0.5f);
      spotFactor =
        (cosAngle - cosHalf) / math::fmax(1e-4f, 1.0f - cosHalf);
      if (spotFactor <= 0.0f) {
        continue;
      }
      if (spotFactor > 1.0f) {
        spotFactor = 1.0f;
      }
    }

    ShadowDepthCache* lCache =
      find_shadow_cache(*bakeCtx.shadowCaches, lght);
    float shadow = 0.0f;
    if (lght->cast_shadows && lCache != NULL && lCache->depth.size() > 0) {
      shadow = light_shadow_at_probe(
        lght, lCache, probePos, toLight, toLight, bakeCtx.viewMat);
    }

    math::vec3 col = (lctl != NULL)
                       ? lctl->color
                       : math::vec3(lght->light_color_power.x,
                                    lght->light_color_power.y,
                                    lght->light_color_power.z);
    math::vec3 lit =
      col * (power * distAtten * spotFactor * (1.0f - shadow));
    for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
      shAcc[c] = shAcc[c] + lit * sh_basis(c, toLight);
    }
  }
}

static math::vec3
read_sh_coeff_rgb_z(const structs::list<float>& data,
                    int dimsX,
                    int dimsY,
                    int zOffset,
                    int px,
                    int py,
                    int pz,
                    int coeff)
{
  const _size base =
    sh_cpu_index_cascade(dimsX, dimsY, zOffset, px, py, pz, coeff, 0);
  if (base + 2 >= data.size()) {
    return math::vec3(0.0f, 0.0f, 0.0f);
  }
  return math::vec3(data[base + 0], data[base + 1], data[base + 2]);
}

static void
write_sh_coeff_z(structs::list<float>& data,
                 int dimsX,
                 int dimsY,
                 int zOffset,
                 int px,
                 int py,
                 int pz,
                 int coeff,
                 const math::vec3& rgb)
{
  const _size base =
    sh_cpu_index_cascade(dimsX, dimsY, zOffset, px, py, pz, coeff, 0);
  if (base + 3 >= data.size()) {
    return;
  }
  data[base + 0] = rgb.x;
  data[base + 1] = rgb.y;
  data[base + 2] = rgb.z;
  data[base + 3] = 1.0f;
}

static math::vec3
read_sh_coeff_rgb(const structs::list<float>& data,
                  int dimsX,
                  int dimsY,
                  int px,
                  int py,
                  int pz,
                  int coeff)
{
  return read_sh_coeff_rgb_z(data, dimsX, dimsY, 0, px, py, pz, coeff);
}

static float
smooth01_cpu(float t)
{
  t = math::fmax(0.0f, math::fmin(1.0f, t));
  return t * t * (3.0f - 2.0f * t);
}

static math::vec3
fibonacci_sphere_dir(int i, int count)
{
  const float ga = 2.39996323f;
  const float fi = (float)i + 0.5f;
  const float fn = (float)count;
  const float y = 1.0f - 2.0f * fi / fn;
  const float r = math::sqrtf(math::fmax(0.0f, 1.0f - y * y));
  const float phi = ga * fi;
  return math::vec3(math::fast_cos(phi) * r, y, math::fast_sin(phi) * r)
    .normal();
}

static math::vec3
eval_sh9_rgb(const math::vec3 shRgb[gi_probe_grid_ctl::SH_COEFF_COUNT],
             const math::vec3& dir)
{
  math::vec3 acc(0.0f, 0.0f, 0.0f);
  for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
    acc = acc + shRgb[c] * sh_basis(c, dir);
  }
  return math::vec3(math::fmax(0.0f, acc.x),
                    math::fmax(0.0f, acc.y),
                    math::fmax(0.0f, acc.z));
}

static bool
fetch_probe_sh_trilinear(const structs::list<float>& data,
                         int dimsX,
                         int dimsY,
                         int dimsZ,
                         const math::vec3& wMin,
                         const math::vec3& wMax,
                         const math::vec3& worldPos,
                         math::vec3 outSh[gi_probe_grid_ctl::SH_COEFF_COUNT])
{
  math::vec3 ext = wMax - wMin;
  if (ext.x <= 1e-6f || ext.y <= 1e-6f || ext.z <= 1e-6f) {
    for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
      outSh[c] = math::vec3(0.0f, 0.0f, 0.0f);
    }
    return false;
  }

  const math::vec3 probeDims((float)dimsX, (float)dimsY, (float)dimsZ);
  math::vec3 gridPos =
    (worldPos - wMin) / ext * probeDims - math::vec3(0.5f, 0.5f, 0.5f);

  const int bx = (int)std::floor(gridPos.x);
  const int by = (int)std::floor(gridPos.y);
  const int bz = (int)std::floor(gridPos.z);
  math::vec3 alpha(gridPos.x - (float)bx,
                   gridPos.y - (float)by,
                   gridPos.z - (float)bz);
  alpha = math::vec3(smooth01_cpu(alpha.x),
                     smooth01_cpu(alpha.y),
                     smooth01_cpu(alpha.z));

  for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
    outSh[c] = math::vec3(0.0f, 0.0f, 0.0f);
  }
  float wSum = 0.0f;

  for (int i = 0; i < 8; ++i) {
    const int ox = i & 1;
    const int oy = (i >> 1) & 1;
    const int oz = (i >> 2) & 1;
    const int px = bx + ox;
    const int py = by + oy;
    const int pz = bz + oz;
    if (px < 0 || py < 0 || pz < 0 || px >= dimsX || py >= dimsY ||
        pz >= dimsZ) {
      continue;
    }
    const float wx = (ox != 0) ? alpha.x : (1.0f - alpha.x);
    const float wy = (oy != 0) ? alpha.y : (1.0f - alpha.y);
    const float wz = (oz != 0) ? alpha.z : (1.0f - alpha.z);
    const float w = wx * wy * wz;
    for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
      outSh[c] = outSh[c] +
                 read_sh_coeff_rgb(data, dimsX, dimsY, px, py, pz, c) * w;
    }
    wSum += w;
  }

  if (wSum <= 1e-6f) {
    return false;
  }
  for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
    outSh[c] = outSh[c] * (1.0f / wSum);
  }
  return true;
}

static math::vec3
eval_probe_field_irradiance(const structs::list<float>& data,
                            int dimsX,
                            int dimsY,
                            int dimsZ,
                            const math::vec3& wMin,
                            const math::vec3& wMax,
                            const math::vec3& worldPos,
                            const math::vec3& normal)
{
  math::vec3 shRgb[gi_probe_grid_ctl::SH_COEFF_COUNT];
  if (!fetch_probe_sh_trilinear(
        data, dimsX, dimsY, dimsZ, wMin, wMax, worldPos, shRgb)) {
    return math::vec3(0.0f, 0.0f, 0.0f);
  }
  math::vec3 n = normal;
  if (n.length2() < 1e-8f) {
    return math::vec3(0.0f, 0.0f, 0.0f);
  }
  return eval_sh9_rgb(shRgb, n.normal());
}

static void
accumulate_sky_probe_sh(
  math::vec3 shAcc[gi_probe_grid_ctl::SH_COEFF_COUNT],
  const math::vec3& skyCol,
  const math::vec3& groundCol,
  float energy)
{
  const int N = gi_probe_grid_ctl::SH_SAMPLE_DIRS;
  const float w = 4.0f * cPI / (float)N;
  for (int i = 0; i < N; ++i) {
    const math::vec3 dir = fibonacci_sphere_dir(i, N);
    const math::vec3 rad = sky_contribution(dir, skyCol, groundCol) * energy;
    for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
      shAcc[c] = shAcc[c] + rad * sh_basis(c, dir) * w;
    }
  }
}

static void
propagate_probe_bounces(structs::list<float>& data,
                        ::scene::scene* sceneRef,
                        int dimsX,
                        int dimsY,
                        int dimsZ,
                        const math::vec3& wMin,
                        const math::vec3& wMax,
                        const math::vec3& cell,
                        int bouncePasses,
                        int traceRays,
                        float maxDist)
{
  if (bouncePasses <= 0 || traceRays <= 0 || sceneRef == NULL) {
    return;
  }

  const float sampleW = 4.0f * cPI / (float)traceRays;
  const float rayOriginBias = 0.02f;
  const float bounceReflect = 1.0f / cPI;

  for (int pass = 0; pass < bouncePasses; ++pass) {
    const float passGain = bounceReflect / (float)(pass + 1);
    structs::list<float> src = data;

    for (int pz = 0; pz < dimsZ; ++pz) {
      for (int py = 0; py < dimsY; ++py) {
        for (int px = 0; px < dimsX; ++px) {
          const math::vec3 probePos(
            wMin.x + cell.x * ((float)px + 0.5f),
            wMin.y + cell.y * ((float)py + 0.5f),
            wMin.z + cell.z * ((float)pz + 0.5f));

          math::vec3 shAdd[gi_probe_grid_ctl::SH_COEFF_COUNT];
          for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
            shAdd[c] = math::vec3(0.0f, 0.0f, 0.0f);
          }

          for (int ri = 0; ri < traceRays; ++ri) {
            const math::vec3 dir = fibonacci_sphere_dir(ri, traceRays);
            geom::ray ray(probePos + dir * rayOriginBias, dir);
            geom::raycast_res res;
            math::vec3 rad(0.0f, 0.0f, 0.0f);

            if (sceneRef->raycast(ray, NULL, res) && res.distance < maxDist) {
              const math::vec3 hitPos = ray.o + dir * res.distance;
              math::vec3 hitN = res.normal;
              if (hitN.length2() < 1e-8f) {
                hitN = -dir;
              } else {
                hitN = hitN.normal();
              }
              const math::vec3 irr = eval_probe_field_irradiance(
                src, dimsX, dimsY, dimsZ, wMin, wMax, hitPos, hitN);
              const math::vec3 alb =
                surface_albedo(res, hitPos);
              rad = alb * irr * passGain;
            }

            for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
              shAdd[c] = shAdd[c] + rad * sh_basis(c, dir) * sampleW;
            }
          }

          for (int c = 0; c < gi_probe_grid_ctl::SH_COEFF_COUNT; ++c) {
            math::vec3 next =
              read_sh_coeff_rgb(src, dimsX, dimsY, px, py, pz, c) + shAdd[c];
            next.x = math::fmax(0.0f, next.x);
            next.y = math::fmax(0.0f, next.y);
            next.z = math::fmax(0.0f, next.z);
            write_sh_coeff(data, dimsX, dimsY, px, py, pz, c, next);
          }
        }
      }
    }
  }
}

static void
blur_sh_probe_grid(structs::list<float>& data,
                   int dimsX,
                   int dimsY,
                   int dimsZ)
{
  structs::list<float> temp = data;
  for (int pz = 0; pz < dimsZ; ++pz) {
    for (int py = 0; py < dimsY; ++py) {
      for (int px = 0; px < dimsX; ++px) {
        for (int coeff = 0; coeff < gi_probe_grid_ctl::SH_COEFF_COUNT; ++coeff) {
          math::vec3 acc(0.0f, 0.0f, 0.0f);
          float wSum = 0.0f;
          for (int dz = -1; dz <= 1; ++dz) {
            for (int dy = -1; dy <= 1; ++dy) {
              for (int dx = -1; dx <= 1; ++dx) {
                const int nx = px + dx;
                const int ny = py + dy;
                const int nz = pz + dz;
                if (nx < 0 || ny < 0 || nz < 0 || nx >= dimsX || ny >= dimsY ||
                    nz >= dimsZ) {
                  continue;
                }
                const float dist2 = (float)(dx * dx + dy * dy + dz * dz);
                const float w = exp(-dist2 * 0.35f);
                acc = acc + read_sh_coeff_rgb(temp, dimsX, dimsY, nx, ny, nz, coeff) * w;
                wSum += w;
              }
            }
          }
          if (wSum > 0.0f) {
            write_sh_coeff(data, dimsX, dimsY, px, py, pz, coeff, acc * (1.0f / wSum));
          }
        }
      }
    }
  }
}

static float
light_shadow_at_probe(::scene::light* lght,
                      const ShadowDepthCache* cache,
                      const math::vec3& worldPos,
                      const math::vec3& toLight,
                      const math::vec3& surfNormal,
                      const math::mat4& viewMat)
{
  if (lght == NULL || !lght->cast_shadows) {
    return 0.0f;
  }
  if (cache == NULL || cache->depth.size() == 0) {
    return 0.0f;
  }

  if (lght->kind == ::scene::light::LIGHT_TYPE_SUN) {
    if (cache->has_sun_projview) {
      return sample_probe_sun_shadow_cpu(
        *cache, worldPos, toLight, surfNormal, lght);
    }
    if (!lght->static_shadow_baked) {
      return 0.0f;
    }
    return sample_probe_sun_shadow_cpu(
      *cache, worldPos, toLight, surfNormal, lght);
  }

  if (lght->kind == ::scene::light::LIGHT_TYPE_OMNI) {
    if (!lght->omni_shadow_baked) {
      return 0.0f;
    }
    math::vec3 lightPos = lght->projector_camera->pos();
    return sample_omni_shadow_cpu(*cache,
                                  worldPos,
                                  lightPos,
                                  lght->range,
                                  lght->omni_face_projview,
                                  toLight,
                                  surfNormal);
  }

  if (!lght->static_shadow_baked) {
    return 0.0f;
  }
  if (!probe_in_shadow_frustum(lght, worldPos)) {
    return 0.0f;
  }
  return sample_directional_shadow_cpu(*cache,
                                       lght->static_shadow_projview,
                                       worldPos,
                                       toLight,
                                       surfNormal,
                                       5e-5f,
                                       4e-4f,
                                       false);
}

static void
collect_bake_lights(::scene::scene* sceneRef,
                    structs::list<data::game_object*>& out)
{
  out.clear_size();

  auto addObj = [&](data::game_object* obj) {
    if (obj == NULL) {
      return;
    }
    if (out.find(obj) != out.end()) {
      return;
    }
    out.push_back(obj);
  };

  if (sceneRef != NULL) {
    for (int li = 0; li < sceneRef->lights.size(); ++li) {
      ::scene::light* lght = sceneRef->lights[li];
      if (lght == NULL ||
          lght->kind == ::scene::light::LIGHT_TYPE_SUN) {
        continue;
      }
      if (lght->owner != NULL) {
        ::scene::light_ctl* lctl = lght->owner->light_ctl().ref();
        if (lctl != NULL) {
          prepare_bake_light_ctl(lctl);
        }
        addObj(lght->owner);
      }
    }
  }
}

static ::scene::light*
find_sun_light(::scene::scene* sceneRef)
{
  if (sceneRef == NULL) {
    return NULL;
  }
  for (int i = 0; i < sceneRef->lights.size(); ++i) {
    ::scene::light* lght = sceneRef->lights[i];
    if (lght != NULL && lght->kind == ::scene::light::LIGHT_TYPE_SUN) {
      return lght;
    }
  }
  return NULL;
}

static GiBakeSun
bake_sun(::scene::scene* sceneRef, bool useSun)
{
  GiBakeSun sun;
  sun.enabled = false;
  sun.cast_shadows = true;
  sun.direction = math::vec3(0.35f, -0.85f, 0.38f).normal();
  sun.color = math::vec3(1.0f);
  sun.intensity = 0.0f;

  ::scene::light* lght = useSun ? find_sun_light(sceneRef) : NULL;
  ::scene::light_ctl* lctl =
    lght != NULL && lght->owner != NULL ? lght->owner->light_ctl().ref() : NULL;
  if (lctl != NULL) {
    sun.enabled = lctl->enabled;
    sun.cast_shadows = lctl->cast_shadows;
    sun.direction = lctl->world_light_dir();
    sun.color = lctl->color;
    sun.intensity = lctl->intensity;
  }
  return sun;
}

void
gi_probe_grid_ctl::bake_sh_probes_cpu(::scene::scene* sceneRef)
{
  if (dims_x < 1) dims_x = 1;
  if (dims_y < 1) dims_y = 1;
  if (dims_z < 1) dims_z = 1;

  const math::vec3 wMin = world_bounds_min();
  const math::vec3 wMax = world_bounds_max();
  const math::vec3 cell = world_cell_size();

  const GiBakeSun sun = bake_sun(sceneRef, use_sun);
  math::vec3 sunDir = sun.direction;
  if (sunDir.length2() < 1e-8f) {
    sunDir = math::vec3(0.3f, 0.4f, -0.85f);
  }
  sunDir = sunDir.normal();
  const math::vec3 sunLightDir = -sunDir;

  sync_scene_lights_for_bake(sceneRef);

  structs::list<ShadowDepthCache> shadowCaches;
  bake_probe_light_shadow_maps(sceneRef, 0.0f, 0.0f, &shadowCaches, wMin, wMax);

  structs::list<data::game_object*> bakeLightObjs;
  collect_bake_lights(sceneRef, bakeLightObjs);

  ::scene::light* sunLight = find_sun_light(sceneRef);
  ShadowDepthCache* sunShadowCache = find_shadow_cache(shadowCaches, sunLight);

  math::mat4 viewMat;
  viewMat.identity();

  const _size required =
    (_size)dims_x * (_size)dims_y * (_size)dims_z *
    (_size)SH_COEFF_COUNT * 4;
  m_sh_cpu.resize(required, 0.0f);

  GiBakeContext bakeCtx;
  bakeCtx.sceneRef = sceneRef;
  bakeCtx.sun = sun;
  bakeCtx.sunLightDir = sunLightDir;
  bakeCtx.sunLight = sunLight;
  bakeCtx.sunShadowCache = sunShadowCache;
  bakeCtx.viewMat = viewMat;
  bakeCtx.bakeLightObjs = &bakeLightObjs;
  bakeCtx.shadowCaches = &shadowCaches;

  clear_bake_tex_cache();

  for (int pz = 0; pz < dims_z; ++pz) {
    for (int py = 0; py < dims_y; ++py) {
      for (int px = 0; px < dims_x; ++px) {
        math::vec3 probePos(wMin.x + cell.x * ((float)px + 0.5f),
                            wMin.y + cell.y * ((float)py + 0.5f),
                            wMin.z + cell.z * ((float)pz + 0.5f));

        math::vec3 shAcc[SH_COEFF_COUNT];
        for (int c = 0; c < SH_COEFF_COUNT; ++c) {
          shAcc[c] = math::vec3(0.0f, 0.0f, 0.0f);
        }

        accumulate_probe_light_sh(bakeCtx, probePos, shAcc);
        accumulate_sky_probe_sh(shAcc, sky_color, ground_color, sky_intensity);

        for (int c = 0; c < SH_COEFF_COUNT; ++c) {
          math::vec3 rgb = shAcc[c];
          rgb.x = math::fmax(0.0f, rgb.x);
          rgb.y = math::fmax(0.0f, rgb.y);
          rgb.z = math::fmax(0.0f, rgb.z);
          write_sh_coeff(m_sh_cpu, dims_x, dims_y, px, py, pz, c, rgb);
        }
      }
    }
  }

  clear_bake_tex_cache();

  const int traceRays = math::fmin(
    math::fmax(rays_per_corner, 1), gi_probe_grid_ctl::SH_SAMPLE_DIRS);
  propagate_probe_bounces(m_sh_cpu,
                          sceneRef,
                          dims_x,
                          dims_y,
                          dims_z,
                          wMin,
                          wMax,
                          cell,
                          bounce_iterations,
                          traceRays,
                          max_trace_dist);

  if (bounce_iterations > 0) {
    blur_sh_probe_grid(m_sh_cpu, dims_x, dims_y, dims_z);
  }

  build_radiance_cascades();
  ensure_sh_gpu();
}

void
gi_probe_grid_ctl::build_radiance_cascades()
{
  const int cc = radiance_cascade_count();
  if (cc <= 1) {
    return;
  }

  structs::list<float> level0 = m_sh_cpu;
  const _size level0Floats =
    (_size)dims_x * (_size)dims_y * (_size)dims_z * (_size)SH_COEFF_COUNT * 4;
  if (level0.size() < level0Floats) {
    return;
  }

  const int totalZ = sh_tex_depth();
  const _size packedFloats =
    (_size)dims_x * (_size)dims_y * (_size)totalZ * 4;
  m_sh_cpu.resize(packedFloats, 0.0f);

  for (int pz = 0; pz < dims_z; ++pz) {
    for (int py = 0; py < dims_y; ++py) {
      for (int px = 0; px < dims_x; ++px) {
        for (int coeff = 0; coeff < SH_COEFF_COUNT; ++coeff) {
          write_sh_coeff_z(m_sh_cpu,
                           dims_x,
                           dims_y,
                           0,
                           px,
                           py,
                           pz,
                           coeff,
                           read_sh_coeff_rgb(
                             level0, dims_x, dims_y, px, py, pz, coeff));
        }
      }
    }
  }

  for (int cascade = 1; cascade < cc; ++cascade) {
    const int parent = cascade - 1;
    const int pdx = cascade_dim(parent, 0);
    const int pdy = cascade_dim(parent, 1);
    const int pdz = cascade_dim(parent, 2);
    const int pzOff = cascade_z_offset(parent);
    const int cdx = cascade_dim(cascade, 0);
    const int cdy = cascade_dim(cascade, 1);
    const int cdz = cascade_dim(cascade, 2);
    const int czOff = cascade_z_offset(cascade);

    for (int pz = 0; pz < cdz; ++pz) {
      for (int py = 0; py < cdy; ++py) {
        for (int px = 0; px < cdx; ++px) {
          for (int coeff = 0; coeff < SH_COEFF_COUNT; ++coeff) {
            math::vec3 acc(0.0f, 0.0f, 0.0f);
            float wSum = 0.0f;
            for (int dz = 0; dz < 2; ++dz) {
              for (int dy = 0; dy < 2; ++dy) {
                for (int dx = 0; dx < 2; ++dx) {
                  const int sx = px * 2 + dx;
                  const int sy = py * 2 + dy;
                  const int sz = pz * 2 + dz;
                  if (sx >= pdx || sy >= pdy || sz >= pdz) {
                    continue;
                  }
                  acc = acc + read_sh_coeff_rgb_z(
                                m_sh_cpu,
                                dims_x,
                                dims_y,
                                pzOff,
                                sx,
                                sy,
                                sz,
                                coeff);
                  wSum += 1.0f;
                }
              }
            }
            if (wSum > 0.0f) {
              acc = acc * (1.0f / wSum);
            }
            write_sh_coeff_z(
              m_sh_cpu, dims_x, dims_y, czOff, px, py, pz, coeff, acc);
          }
        }
      }
    }
  }
}

void
gi_probe_grid_ctl::read_sh_volume_from_gpu()
{
  if (m_sh_tex == NULL) {
    return;
  }
  const int W = sh_tex_width();
  const int H = sh_tex_height();
  const int D = sh_tex_depth();
  const _size required = (_size)W * (_size)H * (_size)D * 4;
  m_sh_cpu.resize(required, 0.0f);
  m_sh_tex->read_rgba_float(&m_sh_cpu[0], required);
}

namespace {

static gl::shader_program* s_shBakeProg = NULL;
static gl::shader_code* s_shBakeFrag = NULL;

static gl::shader_program*
get_sh_bake_program()
{
  if (s_shBakeProg != NULL) {
    return s_shBakeProg;
  }
  if (game_instance == NULL || game_instance->assets == NULL) {
    return NULL;
  }
  data::stored_resource<gl::shader_code>** vertRef =
    game_instance->assets->shader_codes["__screen_vert"];
  if (vertRef == NULL || (*vertRef) == NULL) {
    return NULL;
  }
  gl::shader_code* vert = (*vertRef)->get();
  if (vert == NULL) {
    return NULL;
  }
  if (s_shBakeFrag == NULL) {
    structs::string fragPath = data::resolve_asset_full_filename(
      "./shaders/pipelines/deferred/screenspace/gi_probe_bake.frag");
    structs::hashmap<structs::string, structs::string> defines;
    s_shBakeFrag = new gl::shader_code(
      "__gi_probe_sh_bake_frag", fragPath, rend::consts::FRAGMENT_SHADER, defines);
  }
  s_shBakeProg =
    new gl::shader_program("__gi_probe_sh_bake_prog", vert, s_shBakeFrag);
  return s_shBakeProg;
}

static void
bind_bake_shadowmap(gl::shader_program* prog, ::scene::light* lght, int unit)
{
  rend::context_ifc* ctx = rend::context();
  ctx->active_texture((uint32)unit);
  ctx->bind_texture_2d(lght != NULL && lght->shadowmap != NULL
                         ? lght->shadowmap->handle()
                         : rend::INVALID_TEXTURE);
  const _size loc = prog->get_uniform_locat("light_shadowmap");
  if (loc != cNPOS) {
    prog->uniform1i(loc, unit);
  }
}

static int
bake_shader_light_type(::scene::light* lght)
{
  if (lght == NULL) {
    return 1;
  }
  switch (lght->kind) {
    case ::scene::light::LIGHT_TYPE_SUN:
      return 0;
    case ::scene::light::LIGHT_TYPE_PROJ:
      return 1;
    case ::scene::light::LIGHT_TYPE_PROJ_CONE:
      return 2;
    case ::scene::light::LIGHT_TYPE_OMNI:
      return 3;
    default:
      return 1;
  }
}

static void
set_bake_common_uniforms(gl::shader_program* prog,
                         gi_probe_grid_ctl* grid,
                         int sliceZ,
                         int shCoeff,
                         const math::mat4& viewMat)
{
  const math::vec3 wMin = grid->world_bounds_min();
  const math::vec3 wMax = grid->world_bounds_max();
  const _size volLoc = prog->get_uniform_locat("volume_size");
  if (volLoc != cNPOS) {
    prog->uniform2i(volLoc, grid->dims_x, grid->dims_y);
  }
  prog->uniform1i(prog->get_uniform_locat("volume_slice"), sliceZ);
  prog->uniform1i(prog->get_uniform_locat("sh_coeff"), shCoeff);
  prog->uniform3f(prog->get_uniform_locat("bounds_min"), wMin);
  prog->uniform3f(prog->get_uniform_locat("bounds_max"), wMax);
  prog->uniform3f(prog->get_uniform_locat("probe_dims"),
                math::vec3((float)grid->dims_x,
                           (float)grid->dims_y,
                           (float)grid->dims_z));
  prog->uniform3f(prog->get_uniform_locat("sky_color"), grid->sky_color);
  prog->uniform3f(prog->get_uniform_locat("ground_color"), grid->ground_color);
  prog->uniform16f(prog->get_uniform_locat("view_matrix"), viewMat, false);
}

static void
draw_sh_bake_pass(gl::shader_program* prog,
                  gi_probe_grid_ctl* grid,
                  int sliceZ,
                  int shCoeff,
                  int bakePass,
                  const math::mat4& viewMat)
{
  prog->use();
  set_bake_common_uniforms(prog, grid, sliceZ, shCoeff, viewMat);
  prog->uniform1i(prog->get_uniform_locat("bake_pass"), bakePass);
  gl::framebuffer::draw_screen_quad();
}

static void
bind_sun_bake_uniforms(gl::shader_program* prog,
                       const GiBakeSun& sun,
                       const math::vec3& sunLightDir,
                       ::scene::light* sunLight)
{
  prog->uniform3f(prog->get_uniform_locat("sun_light_dir"), sunLightDir);
  prog->uniform4f(prog->get_uniform_locat("sun_color_intensity"),
                  math::vec4(sun.color.x,
                             sun.color.y,
                             sun.color.z,
                             sun.intensity));
  prog->uniform1i(prog->get_uniform_locat("sun_enabled"), sun.enabled ? 1 : 0);
  int sunCast = (sunLight != NULL && sunLight->cast_shadows && sun.cast_shadows)
                  ? 1
                  : 0;
  prog->uniform1i(prog->get_uniform_locat("sun_cast_shadows"), sunCast);
  prog->uniform1i(prog->get_uniform_locat("light_type"), 0);
  prog->uniform1i(prog->get_uniform_locat("light_cast_shadows"), sunCast);

  int cascadeCount = 1;
  math::vec4 splits(0.0f, 0.0f, 0.0f, 0.0f);
  math::mat4 cascadePv;
  cascadePv.identity();
  if (sunLight != NULL) {
    cascadePv = sunLight->static_shadow_projview;
  }
  prog->uniform1i(prog->get_uniform_locat("sun_cascade_count"), cascadeCount);
  prog->uniform4f(prog->get_uniform_locat("sun_cascade_splits"), splits);
  for (int i = 0; i < 4; ++i) {
    char name[32];
    platf::snprintf(name, sizeof(name), "sun_cascade_projview[%d]", i);
    const math::mat4& m = (i == 0) ? cascadePv : cascadePv;
    prog->uniform16f(prog->get_uniform_locat(name), m, false);
  }
  prog->uniform16f(prog->get_uniform_locat("light_projview"), cascadePv, false);
}

static void
bind_local_light_bake_uniforms(gl::shader_program* prog,
                               data::game_object* lightObj,
                               ::scene::light* lght)
{
  ::scene::light_ctl* lctl =
    (lightObj != NULL) ? lightObj->light_ctl().ref() : NULL;
  if (lctl != NULL) {
    lctl->sync_projector_camera_for_bake();
  }

  math::vec3 lightPos = cVEC_ZERO;
  if (lght != NULL && lght->projector_camera != NULL) {
    lightPos = lght->projector_camera->pos();
  }
  if (lightObj != NULL && lightObj->transform().ref() != NULL) {
    lightObj->transform()->recompute_transform(false);
    lightPos = lightObj->transform()->world().pos();
  }

  math::vec3 col = (lctl != NULL)
                     ? lctl->color
                     : math::vec3(lght->light_color_power.x,
                                  lght->light_color_power.y,
                                  lght->light_color_power.z);
  float power = (lctl != NULL) ? lctl->intensity : lght->light_color_power.w;

  prog->uniform3f(prog->get_uniform_locat("light_pos"), lightPos);
  prog->uniform4f(prog->get_uniform_locat("light_col_pow"),
                  math::vec4(col.x, col.y, col.z, power));
  prog->uniform1f(prog->get_uniform_locat("light_range"), lght->range);
  prog->uniform1i(prog->get_uniform_locat("light_type"),
                  bake_shader_light_type(lght));
  prog->uniform1i(prog->get_uniform_locat("light_cast_shadows"),
                  lght->cast_shadows ? 1 : 0);
  prog->uniform1i(prog->get_uniform_locat("light_static_shadow_baked"),
                  lght->static_shadow_baked ? 1 : 0);
  prog->uniform1i(prog->get_uniform_locat("light_omni_shadow_baked"),
                  lght->omni_shadow_baked ? 1 : 0);

  float cosHalf = 0.0f;
  math::vec3 spotDir = cVEC_ZERO;
  if (lght->kind == ::scene::light::LIGHT_TYPE_PROJ_CONE &&
      lght->projector_camera != NULL) {
    lght->projector_camera->recompute_basis_vectors();
    spotDir = lght->projector_camera->dir().normal();
    cosHalf = math::fast_cos(lght->spot_angle_deg * cDEG2RAD * 0.5f);
  }
  prog->uniform1f(prog->get_uniform_locat("spot_cos_half"), cosHalf);
  prog->uniform3f(prog->get_uniform_locat("light_spot_dir"), spotDir);

  math::mat4 projview = lght->static_shadow_projview;
  prog->uniform16f(prog->get_uniform_locat("light_projview"), projview, false);
  for (int fi = 0; fi < 6; ++fi) {
    char name[32];
    platf::snprintf(name, sizeof(name), "light_omni_projview[%d]", fi);
    prog->uniform16f(prog->get_uniform_locat(name),
                     lght->omni_face_projview[fi],
                     false);
  }
}

} // namespace

void
gi_probe_grid_ctl::bake_sh_probes_gpu(::scene::scene* sceneRef)
{
  if (dims_x < 1) dims_x = 1;
  if (dims_y < 1) dims_y = 1;
  if (dims_z < 1) dims_z = 1;

  gl::shader_program* prog = get_sh_bake_program();
  if (prog == NULL) {
    platf::log("[gi_probe_grid] GPU bake shader unavailable",
               platf::log_type::ERROR);
    return;
  }

  if (!ensure_sh_gpu(true)) {
    return;
  }

  const GiBakeSun sun = bake_sun(sceneRef, use_sun);
  math::vec3 sunDir = sun.direction;
  if (sunDir.length2() < 1e-8f) {
    sunDir = math::vec3(0.3f, 0.4f, -0.85f);
  }
  sunDir = sunDir.normal();
  const math::vec3 sunLightDir = -sunDir;

  const math::vec3 wMin = world_bounds_min();
  const math::vec3 wMax = world_bounds_max();

  sync_scene_lights_for_bake(sceneRef);
  bake_probe_light_shadow_maps(sceneRef, 0.0f, 0.0f, NULL, wMin, wMax);

  structs::list<data::game_object*> bakeLightObjs;
  collect_bake_lights(sceneRef, bakeLightObjs);
  ::scene::light* sunLight = find_sun_light(sceneRef);

  math::mat4 viewMat;
  viewMat.identity();

  rend::context_ifc* gctx = rend::context();
  const int32 prevFbo = gl::framebuffer::current_binding();
  const bool blendWas = gctx->blend_enabled();
  const bool depthWas = gctx->depth_test_enabled();

  // every light's share is added onto the layer
  gctx->set_depth_test(false);
  gctx->set_blend(true);
  gctx->set_blend_func(rend::blend_factor::BLEND_ONE, rend::blend_factor::BLEND_ONE);

  for (int pz = 0; pz < dims_z; ++pz) {
    for (int c = 0; c < SH_COEFF_COUNT; ++c) {
      const int layer = pz * SH_COEFF_COUNT + c;
      if (!m_sh_tex->bind_layer_target((uint32)layer)) {
        continue;
      }
      gctx->set_clear_color(0.0f, 0.0f, 0.0f, 0.0f);
      gctx->clear_color_buffer();

      if (sun.enabled && sun.intensity > 0.0f) {
        bind_bake_shadowmap(prog, sunLight, 0);
        bind_sun_bake_uniforms(prog, sun, sunLightDir, sunLight);
        draw_sh_bake_pass(prog, this, pz, c, 1, viewMat);
      }

      for (int li = 0; li < bakeLightObjs.size(); ++li) {
        data::game_object* lightObj = bakeLightObjs[li];
        if (lightObj == NULL) {
          continue;
        }
        ::scene::light_ctl* lctl = lightObj->light_ctl().ref();
        ::scene::light* lght = (lctl != NULL) ? lctl->light() : NULL;
        if (lght == NULL || !lght->enabled) {
          continue;
        }
        bind_bake_shadowmap(prog, lght, 0);
        bind_local_light_bake_uniforms(prog, lightObj, lght);
        draw_sh_bake_pass(prog, this, pz, c, 2, viewMat);
      }
    }
  }

  gl::framebuffer::bind_binding(prevFbo);
  gctx->set_blend(blendWas);
  gctx->set_depth_test(depthWas);
  gl::shader_program::unuse();
  read_sh_volume_from_gpu();
  m_baked = true;

  if (bounce_iterations > 0) {
    const int traceRays = math::fmin(
      math::fmax(rays_per_corner, 1), gi_probe_grid_ctl::SH_SAMPLE_DIRS);
    propagate_probe_bounces(m_sh_cpu,
                            sceneRef,
                            dims_x,
                            dims_y,
                            dims_z,
                            wMin,
                            wMax,
                            world_cell_size(),
                            bounce_iterations,
                            traceRays,
                            max_trace_dist);
  }
  if (bounce_iterations > 0) {
    blur_sh_probe_grid(m_sh_cpu, dims_x, dims_y, dims_z);
  }
  build_radiance_cascades();
  ensure_sh_gpu();
}

void
gi_probe_grid_ctl::bake()
{
  if (ctx == NULL) {
    return;
  }

  if (dims_x < 1) dims_x = 1;
  if (dims_y < 1) dims_y = 1;
  if (dims_z < 1) dims_z = 1;

  ::scene::scene* sceneRef = NULL;
  ::scene::scene_node* node = ctx->scene_node().ref();
  if (node != NULL) {
    sceneRef = node->get_active_scene();
  }
  if (sceneRef == NULL) {
    sceneRef = ::scene::scene::active_scene;
  }

  if (!m_registered && sceneRef != NULL) {
    sceneRef->register_scene_probe_grid(this);
    m_registered = true;
  }

  bake_sh_probes_cpu(sceneRef);
  m_baked = true;

  const int probeCount = dims_x * dims_y * dims_z;
  char buf[256];
  platf::snprintf(buf,
                   sizeof(buf),
                   "[gi_probe_grid] baked %d probes (%dx%dx%d, %d trace rays, %d bounces, %d rc levels)",
                   probeCount,
                   dims_x,
                   dims_y,
                   dims_z,
                   math::fmin(math::fmax(rays_per_corner, 1),
                              gi_probe_grid_ctl::SH_SAMPLE_DIRS),
                   bounce_iterations,
                   radiance_cascade_count());
  platf::log(buf, platf::log_type::NOTICE);

  deferred_render_ctx* graphics = as_deferred_render_ctx(
    game_instance != NULL ? game_instance->graphics : NULL);
  if (graphics != NULL && graphics->fb_render != NULL) {
    graphics->fb_render->bind();
  }
}

void
gi_probe_grid_ctl::request_bake(bool saveAfter)
{
  m_bake_pending = true;
  m_bake_save_after = saveAfter;
}

void
gi_probe_grid_ctl::process_pending_bakes(::scene::scene* scene)
{
  if (scene == NULL) {
    return;
  }
  for (int i = 0; i < scene->gi_probe_grids.size(); ++i) {
    gi_probe_grid_ctl* grid = scene->gi_probe_grids[i];
    if (grid == NULL || !grid->m_bake_pending) {
      continue;
    }
    grid->m_bake_pending = false;
    const bool saveAfter = grid->m_bake_save_after;
    grid->m_bake_save_after = false;
    grid->bake();
    const structs::string path = grid->baked_file_path();
    if (saveAfter && grid->is_baked() && path != NULL_STR) {
      platf::ensure_directory_for_file(path.cstr());
      grid->save_to_file(path);
    }
  }
}

bool
gi_probe_grid_ctl::save_to_file(const structs::string& path) const
{
  if (!m_baked || m_sh_cpu.size() == 0) {
    return false;
  }

  platf::file_ifc* file = platf::openFile(path.cstr(), "wb");
  if (file == NULL) {
    return false;
  }

  uint32 magic = 0x47495042u;
  uint32 version = 6u;
  int32 dx = dims_x;
  int32 dy = dims_y;
  int32 dz = dims_z;
  uint32 cascadeCount = (uint32)radiance_cascade_count();
  float bm[6] = { bounds_min.x, bounds_min.y, bounds_min.z,
                  bounds_max.x, bounds_max.y, bounds_max.z };

  file->write(&magic, sizeof(uint32), 1);
  file->write(&version, sizeof(uint32), 1);
  file->write(&dx, sizeof(int32), 1);
  file->write(&dy, sizeof(int32), 1);
  file->write(&dz, sizeof(int32), 1);
  file->write(bm, sizeof(float), 6);
  file->write(&cascadeCount, sizeof(uint32), 1);

  uint32 shFloats = (uint32)m_sh_cpu.size();
  file->write(&shFloats, sizeof(uint32), 1);
  if (shFloats > 0) {
    file->write(&m_sh_cpu[0], sizeof(float), shFloats);
  }

  platf::discardFile(file);
  return true;
}

bool
gi_probe_grid_ctl::load_from_file(const structs::string& path)
{
  platf::file_ifc* file = platf::openFile(path.cstr(), "rb");
  if (file == NULL) {
    return false;
  }

  uint32 magic = 0;
  uint32 version = 0;
  int32 dx = 0, dy = 0, dz = 0;
  float bm[6] = { 0.0f };

  file->read(&magic, sizeof(uint32), 1);
  if (magic != 0x47495042u) {
    platf::discardFile(file);
    return false;
  }
  file->read(&version, sizeof(uint32), 1);
  if (version != 5u && version != 6u) {
    platf::discardFile(file);
    char buf[256];
    platf::snprintf(buf,
                     sizeof(buf),
                     "[gi_probe_grid] %s is format v%u (need v5/v6); rebake",
                     path.cstr(),
                     version);
    platf::log(buf, platf::log_type::WARNING);
    return false;
  }
  file->read(&dx, sizeof(int32), 1);
  file->read(&dy, sizeof(int32), 1);
  file->read(&dz, sizeof(int32), 1);
  file->read(bm, sizeof(float), 6);

  uint32 cascadeCount = 1u;
  if (version >= 6u) {
    file->read(&cascadeCount, sizeof(uint32), 1);
  }

  if (dx <= 0 || dy <= 0 || dz <= 0) {
    platf::discardFile(file);
    return false;
  }

  dims_x = dx;
  dims_y = dy;
  dims_z = dz;
  bounds_min = math::vec3(bm[0], bm[1], bm[2]);
  bounds_max = math::vec3(bm[3], bm[4], bm[5]);

  uint32 shFloats = 0;
  file->read(&shFloats, sizeof(uint32), 1);
  const _size level0Expected =
    (_size)dims_x * (_size)dims_y * (_size)dims_z *
    (_size)SH_COEFF_COUNT * 4;
  const _size packedExpected =
    (_size)dims_x * (_size)dims_y * (_size)sh_tex_depth() * 4;
  if (version >= 6u) {
    if ((_size)shFloats != packedExpected) {
      platf::discardFile(file);
      return false;
    }
  } else if ((_size)shFloats != level0Expected) {
    platf::discardFile(file);
    return false;
  }

  m_sh_cpu.resize(shFloats, 0.0f);
  file->read(&m_sh_cpu[0], sizeof(float), shFloats);
  platf::discardFile(file);

  if (version == 5u) {
    build_radiance_cascades();
  }
  (void)cascadeCount;

  ensure_sh_gpu();
  m_baked = true;
  return true;
}

structs::string
gi_probe_grid_ctl::baked_file_path() const
{
  data::og_instance* inst =
    ctx != NULL ? mDYN_CAST(data::og_instance*, ctx->id.graph) : NULL;
  if (inst == NULL || inst->definition == NULL) {
    return NULL_STR;
  }
  return og_sidecar_directory(inst->definition->storage_path) +
         "/giprobes.bin";
}

void
gi_probe_grid_ctl::load_baked_file()
{
  if (m_baked_file_tried || is_baked()) {
    return;
  }

  const structs::string path = baked_file_path();
  if (path == NULL_STR) {
    return;
  }
  if (!platf::fileExists(path.cstr())) {
    return;
  }

  m_baked_file_tried = true;

  if (load_from_file(path)) {
    char buf[256];
    platf::snprintf(buf,
                     sizeof(buf),
                     "[gi_probe_grid] loaded baked probes from %s",
                     path.cstr());
    platf::log(buf, platf::log_type::NOTICE);
  }
}

void
gi_probe_grid_ctl::debug_draw(bool xray) const
{
  math::vec3 wMin = world_bounds_min();
  math::vec3 wMax = world_bounds_max();
  ::scene::visual::debug::draw_box(
    wMin, wMax, 1.5f, xray,
    math::vec4(m_baked ? 0.2f : 0.85f,
               m_baked ? 0.85f : 0.2f,
               0.2f,
               1.0f));

  math::vec3 cell = world_cell_size();
  math::vec3 cellMin = wMin;
  math::vec3 cellMax = wMin + cell;
  ::scene::visual::debug::draw_box(
    cellMin, cellMax, 1.5f, xray, math::vec4(0.0f, 0.6f, 1.0f, 1.0f));
}

void
gi_probe_grid_ctl::to_json(data::json::object* changes_obj)
{
  if (!enabled) {
    (*changes_obj)["enabled"] = data::json::value(false);
  }
  data::json::array bmin;
  bmin.push(data::json::value((double)bounds_min.x));
  bmin.push(data::json::value((double)bounds_min.y));
  bmin.push(data::json::value((double)bounds_min.z));
  (*changes_obj)["bounds_min"] = data::json::value(bmin);

  data::json::array bmax;
  bmax.push(data::json::value((double)bounds_max.x));
  bmax.push(data::json::value((double)bounds_max.y));
  bmax.push(data::json::value((double)bounds_max.z));
  (*changes_obj)["bounds_max"] = data::json::value(bmax);

  (*changes_obj)["dims_x"] = data::json::value((double)dims_x);
  (*changes_obj)["dims_y"] = data::json::value((double)dims_y);
  (*changes_obj)["dims_z"] = data::json::value((double)dims_z);
  (*changes_obj)["voxel_scale"] = data::json::value((double)voxel_scale);

  data::json::array unitHalfArr;
  unitHalfArr.push(data::json::value((double)unit_half.x));
  unitHalfArr.push(data::json::value((double)unit_half.y));
  unitHalfArr.push(data::json::value((double)unit_half.z));
  (*changes_obj)["unit_half"] = data::json::value(unitHalfArr);

  data::json::array skyArr;
  skyArr.push(data::json::value((double)sky_color.x));
  skyArr.push(data::json::value((double)sky_color.y));
  skyArr.push(data::json::value((double)sky_color.z));
  (*changes_obj)["sky_color"] = data::json::value(skyArr);

  data::json::array grndArr;
  grndArr.push(data::json::value((double)ground_color.x));
  grndArr.push(data::json::value((double)ground_color.y));
  grndArr.push(data::json::value((double)ground_color.z));
  (*changes_obj)["ground_color"] = data::json::value(grndArr);

  if (sky_intensity != 0.12f) {
    (*changes_obj)["sky_intensity"] = data::json::value((double)sky_intensity);
  }
  (*changes_obj)["energy_multiplier"] = data::json::value(energy_multiplier);
  if (far_sample_cells != 3.0f) {
    (*changes_obj)["far_sample_cells"] = data::json::value(far_sample_cells);
  }
  if (reflection_mix != 0.45f) {
    (*changes_obj)["reflection_mix"] = data::json::value(reflection_mix);
  }
  if (ssao_probe_mix != 0.0f) {
    (*changes_obj)["ssao_probe_mix"] = data::json::value(ssao_probe_mix);
  }
  if (ao_radius != 1.5f) {
    (*changes_obj)["ao_radius"] = data::json::value(ao_radius);
  }
  if (ao_intensity != 2.0f) {
    (*changes_obj)["ao_intensity"] = data::json::value(ao_intensity);
  }
  if (ao_bias != 0.05f) {
    (*changes_obj)["ao_bias"] = data::json::value(ao_bias);
  }
  if (ao_contrast != 1.12f) {
    (*changes_obj)["ao_contrast"] = data::json::value(ao_contrast);
  }
  (*changes_obj)["rays_per_corner"] = data::json::value((double)rays_per_corner);
  if (use_sun) {
    (*changes_obj)["use_sun"] = data::json::value(true);
  }
  (*changes_obj)["max_trace_dist"] = data::json::value(max_trace_dist);
      if (bounce_iterations != 2) {
    (*changes_obj)["bounce_iterations"] =
      data::json::value((double)bounce_iterations);
  }
}

void
gi_probe_grid_ctl::from_json(data::json::object* changes_obj)
{
  if ((*changes_obj)["enabled"].type() == data::json::value::TYPE_BOOLEAN) {
    enabled = (*changes_obj)["enabled"].unwrap<bool>();
  }
  if ((*changes_obj)["bounds_min"].type() == data::json::value::TYPE_ARRAY) {
    data::json::array& a =
      (*changes_obj)["bounds_min"].unwrap<data::json::array>();
    if (a.size() >= 3) {
      bounds_min.x = (float)a[0].unwrap<double>();
      bounds_min.y = (float)a[1].unwrap<double>();
      bounds_min.z = (float)a[2].unwrap<double>();
    }
  }
  if ((*changes_obj)["bounds_max"].type() == data::json::value::TYPE_ARRAY) {
    data::json::array& a =
      (*changes_obj)["bounds_max"].unwrap<data::json::array>();
    if (a.size() >= 3) {
      bounds_max.x = (float)a[0].unwrap<double>();
      bounds_max.y = (float)a[1].unwrap<double>();
      bounds_max.z = (float)a[2].unwrap<double>();
    }
  }
  if ((*changes_obj)["dims_x"].type() == data::json::value::TYPE_NUMBER) {
    dims_x = (int)(*changes_obj)["dims_x"].unwrap<double>();
  }
  if ((*changes_obj)["dims_y"].type() == data::json::value::TYPE_NUMBER) {
    dims_y = (int)(*changes_obj)["dims_y"].unwrap<double>();
  }
  if ((*changes_obj)["dims_z"].type() == data::json::value::TYPE_NUMBER) {
    dims_z = (int)(*changes_obj)["dims_z"].unwrap<double>();
  }
  if ((*changes_obj)["voxel_scale"].type() == data::json::value::TYPE_NUMBER) {
    voxel_scale = (float)(*changes_obj)["voxel_scale"].unwrap<double>();
  }
  if ((*changes_obj)["unit_half"].type() == data::json::value::TYPE_ARRAY) {
    data::json::array& a =
      (*changes_obj)["unit_half"].unwrap<data::json::array>();
    if (a.size() >= 3) {
      unit_half.x = (float)a[0].unwrap<double>();
      unit_half.y = (float)a[1].unwrap<double>();
      unit_half.z = (float)a[2].unwrap<double>();
    }
  }
  if ((*changes_obj)["sky_color"].type() == data::json::value::TYPE_ARRAY) {
    data::json::array& a =
      (*changes_obj)["sky_color"].unwrap<data::json::array>();
    if (a.size() >= 3) {
      sky_color.x = (float)a[0].unwrap<double>();
      sky_color.y = (float)a[1].unwrap<double>();
      sky_color.z = (float)a[2].unwrap<double>();
    }
  }
  if ((*changes_obj)["ground_color"].type() == data::json::value::TYPE_ARRAY) {
    data::json::array& a =
      (*changes_obj)["ground_color"].unwrap<data::json::array>();
    if (a.size() >= 3) {
      ground_color.x = (float)a[0].unwrap<double>();
      ground_color.y = (float)a[1].unwrap<double>();
      ground_color.z = (float)a[2].unwrap<double>();
    }
  }
  if ((*changes_obj)["sky_intensity"].type() ==
      data::json::value::TYPE_NUMBER) {
    sky_intensity =
      (float)(*changes_obj)["sky_intensity"].unwrap<double>();
  }
  if ((*changes_obj)["energy_multiplier"].type() ==
      data::json::value::TYPE_NUMBER) {
    energy_multiplier =
      (float)(*changes_obj)["energy_multiplier"].unwrap<double>();
  } else if ((*changes_obj)["ambient_intensity"].type() ==
             data::json::value::TYPE_NUMBER) {
    energy_multiplier = 1.0f;
  }
  if ((*changes_obj)["far_sample_cells"].type() ==
      data::json::value::TYPE_NUMBER) {
    far_sample_cells =
      (float)(*changes_obj)["far_sample_cells"].unwrap<double>();
  }
  if ((*changes_obj)["reflection_mix"].type() ==
      data::json::value::TYPE_NUMBER) {
    reflection_mix =
      (float)(*changes_obj)["reflection_mix"].unwrap<double>();
  }
  if ((*changes_obj)["ssao_probe_mix"].type() ==
      data::json::value::TYPE_NUMBER) {
    ssao_probe_mix =
      (float)(*changes_obj)["ssao_probe_mix"].unwrap<double>();
  }
  if ((*changes_obj)["ao_radius"].type() == data::json::value::TYPE_NUMBER) {
    ao_radius = (float)(*changes_obj)["ao_radius"].unwrap<double>();
  }
  if ((*changes_obj)["ao_intensity"].type() ==
      data::json::value::TYPE_NUMBER) {
    ao_intensity = (float)(*changes_obj)["ao_intensity"].unwrap<double>();
  }
  if ((*changes_obj)["ao_bias"].type() == data::json::value::TYPE_NUMBER) {
    ao_bias = (float)(*changes_obj)["ao_bias"].unwrap<double>();
  }
  if ((*changes_obj)["ao_contrast"].type() == data::json::value::TYPE_NUMBER) {
    ao_contrast = (float)(*changes_obj)["ao_contrast"].unwrap<double>();
  }
  if ((*changes_obj)["use_sun"].type() == data::json::value::TYPE_BOOLEAN) {
    use_sun = (*changes_obj)["use_sun"].unwrap<bool>();
  }
  if ((*changes_obj)["rays_per_corner"].type() ==
      data::json::value::TYPE_NUMBER) {
    rays_per_corner =
      (int)(*changes_obj)["rays_per_corner"].unwrap<double>();
  }
  if ((*changes_obj)["max_trace_dist"].type() ==
      data::json::value::TYPE_NUMBER) {
    max_trace_dist = (float)(*changes_obj)["max_trace_dist"].unwrap<double>();
  }
  if ((*changes_obj)["bounce_iterations"].type() ==
      data::json::value::TYPE_NUMBER) {
    bounce_iterations =
      (int)(*changes_obj)["bounce_iterations"].unwrap<double>();
  }
}

} // namespace effects
} // namespace visual
} // namespace scene
