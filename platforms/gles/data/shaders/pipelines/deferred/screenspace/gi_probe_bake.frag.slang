#include "pipelines/deferred/lib/gi_probe_sh.slang"

#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

uniform int2 volume_size;
uniform int volume_slice;
uniform int sh_coeff;
uniform int bake_pass;

uniform Sampler2D light_shadowmap;
uniform float4x4 view_matrix;

uniform float3 bounds_min;
uniform float3 bounds_max;
uniform float3 probe_dims;

uniform float3 sun_light_dir;
uniform float4 sun_color_intensity;
uniform int sun_enabled;
uniform int sun_cast_shadows;
uniform int sun_cascade_count;
uniform float4 sun_cascade_splits;
uniform float4x4 sun_cascade_projview[4];

uniform float3 light_pos;
uniform float4 light_col_pow;
uniform float light_range;
uniform float spot_cos_half;
uniform float3 light_spot_dir;
uniform int light_type;
uniform int light_cast_shadows;
uniform int light_static_shadow_baked;
uniform int light_omni_shadow_baked;
uniform float4x4 light_projview;
uniform float4x4 light_omni_projview[6];

uniform float3 sky_color;
uniform float3 ground_color;

static const int PASS_SUN = 1;
static const int PASS_LIGHT = 2;

static const int LT_SUN = 0;
static const int LT_PROJ = 1;
static const int LT_PROJ_CONE = 2;
static const int LT_OMNI = 3;

float slope_scaled_bias(float3 N, float3 L, float minBias, float maxBias)
{
  float ndl = clamp(dot(N, L), 0.0, 1.0);
  float slope = sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.1);
  return clamp(minBias + maxBias * slope, minBias, maxBias * 2.0);
}

int select_omni_face(float3 dir)
{
  float3 ad = abs(dir);
  float ma = max(ad.x, max(ad.y, ad.z));
  if (ma == ad.x) {
    return dir.x > 0.0 ? 0 : 1;
  }
  if (ma == ad.y) {
    return dir.y > 0.0 ? 2 : 3;
  }
  return dir.z > 0.0 ? 4 : 5;
}

float sample_directional_shadow(float3 worldPos, float3 toLight, bool infiniteLight)
{
  float4 lsp = mul(float4(worldPos, 1.0), light_projview);
  if (abs(lsp.w) < 1e-8) {
    return infiniteLight ? 0.0 : 1.0;
  }
  float3 ls = lsp.xyz / lsp.w;
  if (any(ls < float3(-1.0)) || any(ls > float3(1.0))) {
    return infiniteLight ? 0.0 : 1.0;
  }
  float3 ndc = ls * 0.5 + 0.5;
  float bias = slope_scaled_bias(toLight, toLight, 5e-5, 4e-4);
  float closest = light_shadowmap.Sample(ndc.xy).r;
  return (ndc.z - bias > closest) ? 1.0 : 0.0;
}

float sample_omni_shadow(float3 worldPos, float3 toLight)
{
  float3 toFrag = worldPos - light_pos;
  float dist = length(toFrag);
  if (dist > light_range || dist < 1e-4) {
    return 0.0;
  }
  float3 dir = toFrag / dist;
  int face = select_omni_face(dir);
  float4 lsp = mul(float4(worldPos, 1.0), light_omni_projview[face]);
  if (abs(lsp.w) < 1e-8) {
    return 0.0;
  }
  float3 ls = lsp.xyz / lsp.w;
  if (any(ls < float3(-1.0)) || any(ls > float3(1.0))) {
    return 0.0;
  }
  float3 ndc = ls * 0.5 + 0.5;
  float2 uv = float2((float(face) + ndc.x) / 6.0, ndc.y);
  float bias = slope_scaled_bias(toLight, toLight, 3e-5, 3e-4);
  float closest = light_shadowmap.Sample(uv).r;
  return (ndc.z - bias > closest) ? 1.0 : 0.0;
}

float sample_sun_shadow(float3 worldPos, float3 toLight)
{
  float4 lsp = mul(float4(worldPos, 1.0), sun_cascade_projview[0]);
  if (abs(lsp.w) < 1e-8) {
    return 0.0;
  }
  float3 ls = lsp.xyz / lsp.w;
  if (any(ls < float3(-1.0)) || any(ls > float3(1.0))) {
    return 0.0;
  }
  float3 ndc = ls * 0.5 + 0.5;
  float2 uv = ndc.xy;
  float bias = slope_scaled_bias(toLight, toLight, 6e-5, 1.8e-4);
  float closest = light_shadowmap.Sample(uv).r;
  return (ndc.z - bias > closest) ? 1.0 : 0.0;
}

float light_shadow_at(float3 probePos, float3 toLight)
{
  if (light_cast_shadows == 0) {
    return 0.0;
  }
  if (light_type == LT_SUN) {
    if (sun_cast_shadows == 0) {
      return 0.0;
    }
    return sample_sun_shadow(probePos, toLight);
  }
  if (light_type == LT_OMNI) {
    if (light_omni_shadow_baked == 0) {
      return 0.0;
    }
    return sample_omni_shadow(probePos, toLight);
  }
  if (light_static_shadow_baked == 0) {
    return 0.0;
  }
  return sample_directional_shadow(probePos, toLight, false);
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  int2 gid = int2(pin.pass_uv * float2(volume_size));
  if (any(gid >= volume_size)) {
    discard;
  }

  int px = gid.x;
  int py = gid.y;
  int pz = volume_slice;

  float3 ext = bounds_max - bounds_min;
  float3 cell = ext / max(probe_dims, float3(1.0));
  float3 probePos = bounds_min + cell * (float3(px, py, pz) + 0.5);

  int c = sh_coeff;
  float3 accum = float3(0.0);

  if (bake_pass == PASS_SUN) {
    if (sun_enabled != 0 && sun_color_intensity.w > 0.0) {
      float shadow = light_shadow_at(probePos, sun_light_dir);
      float3 lit = sun_color_intensity.rgb *
                 (sun_color_intensity.w * (1.0 - shadow));
      accum = lit * gi_sh_basis(c, sun_light_dir);
    }
  } else if (bake_pass == PASS_LIGHT) {
    float power = light_col_pow.w;
    if (power > 0.0 && light_range > 0.0) {
      float3 toLight = light_pos - probePos;
      float ldist = length(toLight);
      if (ldist > 1e-4 && ldist < light_range) {
        toLight /= ldist;
        float distNorm = ldist / light_range;
        float distAtten = 1.0 - distNorm * distNorm;
        float spotFactor = 1.0;
        if (light_type == LT_PROJ_CONE) {
          float cosAngle = dot(-toLight, normalize(light_spot_dir));
          spotFactor = (cosAngle - spot_cos_half) /
                       max(1.0 - spot_cos_half, 1e-4);
          spotFactor = clamp(spotFactor, 0.0, 1.0);
        }
        if (spotFactor > 0.0 && distAtten > 0.0) {
          float shadow = light_shadow_at(probePos, toLight);
          float3 lit = light_col_pow.rgb *
                     (power * distAtten * spotFactor * (1.0 - shadow));
          accum = lit * gi_sh_basis(c, toLight);
        }
      }
    }
  }

  if (dot(accum, accum) <= 1e-12) {
    discard;
  }
  pout.fragColor = float4(accum, 1.0);
  return pout;
}
