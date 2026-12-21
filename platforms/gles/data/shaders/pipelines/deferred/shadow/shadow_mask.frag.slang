#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

uniform Sampler2D screen_position;
uniform Sampler2D screen_normal;
uniform Sampler2D screen_depth;

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;

uniform float3 light_pos;
uniform float3 light_dir;
uniform Sampler2D light_shadowmap;
uniform Sampler2D light_shadowmap_dynamic;
uniform float4x4 light_projection_view;
uniform float4x4 light_omni_projview[6];
uniform float4x4 light_sun_cascade_projview[4];
uniform float4 light_sun_cascade_splits;
uniform int sun_cascade_count;
// the sun's static shadows baked over the world (in light_shadowmap): the
// cascades (light_shadowmap_dynamic) are live on top of it
uniform int sun_world_static;
uniform float4x4 light_sun_world_projview;

uniform float4 light_col_pow;
uniform float light_range;
uniform float spot_cos_angle;
uniform int light_type;
uniform int use_dynamic_shadow;
uniform int omni_shadow_baked;
uniform int static_shadow_baked;
uniform int cast_shadows;

float slope_scaled_bias(float3 N, float3 L, float minBias, float maxBias)
{
  float ndl = clamp(dot(N, L), 0.0, 1.0);
  float slope = sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.1);
  return clamp(minBias + maxBias * slope, minBias, maxBias * 2.0);
}

float sample_directional_shadow_hard(float3 fragWorldPos, Sampler2D shadowMap,
                                     float3 N, float3 L, bool infiniteLight)
{
  float4 fragPosLightSpace = mul(float4(fragWorldPos, 1.0), light_projection_view);
  float3 lightSpace = fragPosLightSpace.xyz / fragPosLightSpace.w;

  if(any(lightSpace < float3(-1.0)) ||
     any(lightSpace > float3(1.0))) {
    return infiniteLight ? 0.0 : 1.0;
  }

  float3 ndc = lightSpace * 0.5 + 0.5;
  float currentDepth = ndc.z;
  float2 uv = ndc.xy;
  float bias = slope_scaled_bias(N, L, 0.00005, 0.0004);
  float closestDepth = shadowMap.Sample(uv).r;
  return (currentDepth - bias > closestDepth) ? 1.0 : 0.0;
}

int select_omni_face(float3 dir)
{
  float3 ad = abs(dir);
  float ma = max(ad.x, max(ad.y, ad.z));
  if(ma == ad.x) {
    return dir.x > 0.0 ? 0 : 1;
  }
  if(ma == ad.y) {
    return dir.y > 0.0 ? 2 : 3;
  }
  return dir.z > 0.0 ? 4 : 5;
}

float sample_omni_shadow_map_hard(float3 fragWorldPos, Sampler2D shadowMap, float3 N, float3 L)
{
  float3 toFrag = fragWorldPos - light_pos;
  float dist = length(toFrag);
  if(dist > light_range || dist < 1e-4) {
    return 0.0;
  }

  float3 dir = toFrag / dist;
  int face = select_omni_face(dir);
  float4 lsp = mul(float4(fragWorldPos, 1.0), light_omni_projview[face]);
  float3 ls = lsp.xyz / lsp.w;

  if(any(ls < float3(-1.0)) || any(ls > float3(1.0))) {
    return 0.0;
  }

  float3 ndc = ls * 0.5 + 0.5;
  float currentDepth = ndc.z;
  float2 uv = float2((float(face) + ndc.x) / 6.0, ndc.y);
  float bias = slope_scaled_bias(N, L, 0.00003, 0.0003);
  float closestDepth = shadowMap.Sample(uv).r;
  return (currentDepth - bias > closestDepth) ? 1.0 : 0.0;
}

float4x4 sun_cascade_matrix(int cascade)
{
  if(cascade <= 0) {
    return light_sun_cascade_projview[0];
  }
  if(cascade == 1) {
    return light_sun_cascade_projview[1];
  }
  if(cascade == 2) {
    return light_sun_cascade_projview[2];
  }
  return light_sun_cascade_projview[3];
}

int sun_select_cascade(float3 fragWorldPos)
{
  float viewDepth = -(mul(float4(fragWorldPos, 1.0), viewMatrix)).z;
  int cc = max(sun_cascade_count, 1);
  int ci = cc - 1;
  if(viewDepth <= light_sun_cascade_splits.x) {
    ci = 0;
  } else if(viewDepth <= light_sun_cascade_splits.y) {
    ci = 1;
  } else if(viewDepth <= light_sun_cascade_splits.z) {
    ci = 2;
  }
  return clamp(ci, 0, cc - 1);
}

static const float SUN_CASCADE_TRANSITION_REGION = 0.15;
static const float SUN_CASCADE_PROJ_MARGIN = 0.02;

float sun_cascade_split_at(int splitIndex)
{
  if(splitIndex <= 0) {
    return light_sun_cascade_splits.x;
  }
  if(splitIndex == 1) {
    return light_sun_cascade_splits.y;
  }
  if(splitIndex == 2) {
    return light_sun_cascade_splits.z;
  }
  return light_sun_cascade_splits.w;
}

float sun_cascade_near_z(int ci)
{
  if(ci <= 0) {
    return 0.0;
  }
  return sun_cascade_split_at(ci - 1);
}

float sun_cascade_far_z(int ci)
{
  return sun_cascade_split_at(ci);
}

float sun_cascade_margin_from_ls(float3 ls)
{
  float4 distToEdges;
  distToEdges.xy = float2(1.0 - SUN_CASCADE_PROJ_MARGIN) - abs(ls.xy);
  distToEdges.z = ls.z - (-1.0 + SUN_CASCADE_PROJ_MARGIN);
  distToEdges.w = (1.0 - SUN_CASCADE_PROJ_MARGIN) - ls.z;
  return min(min(distToEdges.x, distToEdges.y), min(distToEdges.z, distToEdges.w));
}

float sun_cascade_margin_distance(int ci, float3 fragWorldPos)
{
  float4 lsp = mul(float4(fragWorldPos, 1.0), sun_cascade_matrix(ci));
  float3 ls = lsp.xyz / lsp.w;
  return sun_cascade_margin_from_ls(ls);
}

int sun_find_cascade(float3 fragWorldPos, int cc, out float outMargin)
{
  outMargin = -1.0;
  for(int i = 0; i < cc; ++i) {
    float4 lsp = mul(float4(fragWorldPos, 1.0), sun_cascade_matrix(i));
    float3 ls = lsp.xyz / lsp.w;
    float margin = sun_cascade_margin_from_ls(ls);
    if(margin > 0.0) {
      outMargin = margin;
      return i;
    }
  }
  return cc - 1;
}

float sun_next_cascade_blend_amount(int ci, float viewDepth, float cascadeMargin)
{
  float splitNear = sun_cascade_near_z(ci);
  float splitFar = sun_cascade_far_z(ci);
  float cascadeRange = max(splitFar - splitNear, 1e-3);
  float distToFarEdge = (splitFar - viewDepth) / cascadeRange;
  distToFarEdge = max(distToFarEdge, cascadeMargin);
  return clamp(1.0 - distToFarEdge / SUN_CASCADE_TRANSITION_REGION, 0.0, 1.0);
}

float sample_sun_cascade_at(int ci, float3 fragWorldPos, Sampler2D shadowMap, float3 N, float3 L)
{
  int cc = max(sun_cascade_count, 1);
  ci = clamp(ci, 0, cc - 1);

  float4 lsp = mul(float4(fragWorldPos, 1.0), sun_cascade_matrix(ci));
  float3 ls = clamp(lsp.xyz / lsp.w, float3(-0.995), float3(0.995));
  float3 ndc = ls * 0.5 + 0.5;

  float ccF = float(cc);
  float2 uv = float2((float(ci) + ndc.x) / ccF, ndc.y);

  float cascadeBaseBias[4];
  cascadeBaseBias[0] = 0.00015;
  cascadeBaseBias[1] = 0.00035;
  cascadeBaseBias[2] = 0.00080;
  cascadeBaseBias[3] = 0.00160;
  float bb = cascadeBaseBias[clamp(ci, 0, 3)];
  float bias = slope_scaled_bias(N, L, bb, bb * 3.0);
  float closestDepth = shadowMap.Sample(uv).r;
  return (ndc.z - bias > closestDepth) ? 1.0 : 0.0;
}

float sample_sun_csm_shadow_hard(float3 fragWorldPos, Sampler2D shadowMap, float3 N, float3 L)
{
  int cc = max(sun_cascade_count, 1);
  float cascadeMargin = 0.0;
  int ci = sun_find_cascade(fragWorldPos, cc, cascadeMargin);
  float viewDepth = -(mul(float4(fragWorldPos, 1.0), viewMatrix)).z;
  float shadow = sample_sun_cascade_at(ci, fragWorldPos, shadowMap, N, L);

  if(ci + 1 < cc) {
    float blend = sun_next_cascade_blend_amount(ci, viewDepth, cascadeMargin);
    if(blend > 0.001) {
      float nextMargin = sun_cascade_margin_distance(ci + 1, fragWorldPos);
      blend *= clamp(nextMargin / SUN_CASCADE_PROJ_MARGIN, 0.0, 1.0);
      if(blend > 0.001) {
        float nextShadow = sample_sun_cascade_at(ci + 1, fragWorldPos, shadowMap, N, L);
        shadow = lerp(shadow, nextShadow, blend);
      }
    }
  }

  return shadow;
}

float sample_sun_world_shadow_hard(float3 fragWorldPos, float3 N, float3 L)
{
  float4 lsp = mul(float4(fragWorldPos, 1.0), light_sun_world_projview);
  float3 ls = lsp.xyz / lsp.w;
  if(any(ls < float3(-1.0)) || any(ls > float3(1.0))) {
    return 0.0;
  }
  float3 ndc = ls * 0.5 + 0.5;
  float bias = slope_scaled_bias(N, L, 0.00006, 0.0003);
  return (ndc.z - bias > light_shadowmap.Sample(ndc.xy).r) ? 1.0 : 0.0;
}

float compute_shadow_factor(float3 fragWorldPos, float3 fragWorldNormal, float3 toLight)
{
  bool useShadow = false;
  if(light_type == 3) {
    useShadow = omni_shadow_baked > 0;
  } else {
    useShadow = static_shadow_baked > 0 && cast_shadows > 0;
  }
  if(!useShadow) {
    return 0.0;
  }

  float lightShadow = 0.0;
  bool infiniteLight = light_type == 0;
  if(light_type == 0 && sun_world_static > 0) {
    // the live cascades over the baked world map
    return max(sample_sun_csm_shadow_hard(fragWorldPos, light_shadowmap_dynamic, fragWorldNormal, toLight),
               sample_sun_world_shadow_hard(fragWorldPos, fragWorldNormal, toLight));
  }
  if(light_type == 3) {
    lightShadow = sample_omni_shadow_map_hard(fragWorldPos, light_shadowmap, fragWorldNormal, toLight);
  } else if(light_type == 0) {
    lightShadow = sample_sun_csm_shadow_hard(fragWorldPos, light_shadowmap, fragWorldNormal, toLight);
  } else {
    lightShadow = sample_directional_shadow_hard(fragWorldPos, light_shadowmap, fragWorldNormal, toLight, infiniteLight);
  }

  if(use_dynamic_shadow > 0) {
    float dynShadow = 0.0;
    if(light_type == 3) {
      dynShadow = sample_omni_shadow_map_hard(fragWorldPos, light_shadowmap_dynamic, fragWorldNormal, toLight);
    } else if(light_type == 0) {
      dynShadow = sample_sun_csm_shadow_hard(fragWorldPos, light_shadowmap_dynamic, fragWorldNormal, toLight);
    } else {
      dynShadow = sample_directional_shadow_hard(fragWorldPos, light_shadowmap_dynamic, fragWorldNormal, toLight, infiniteLight);
    }
    lightShadow = max(lightShadow, dynShadow);
  }
  return lightShadow;
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  if(screen_depth.Sample(pin.pass_uv).r >= 0.9999) {
    pout.fragColor = float4(0.0, 0.0, 0.0, 1.0);
    return pout;
  }

  float3 fragWorldPos = screen_position.Sample(pin.pass_uv).xyz;
  float3 fragWorldNormal = normalize(screen_normal.Sample(pin.pass_uv).xyz);

  if(light_col_pow.w <= 0.0) {
    pout.fragColor = float4(0.0);
    return pout;
  }

  float3 toLight;
  float distAtten = 1.0;
  float spotFactor = 1.0;

  if(light_type == 0) {
    toLight = normalize(-light_dir);
  } else {
    float3 lightDelta = light_pos - fragWorldPos;
    float dist = length(lightDelta);
    toLight = lightDelta / max(dist, 1e-4);
    distAtten = clamp(1.0 - pow(dist / max(light_range, 0.01), 2.0), 0.0, 1.0);

    if(light_type == 2) {
      float cosAngle = dot(-toLight, normalize(light_dir));
      spotFactor = smoothstep(spot_cos_angle, spot_cos_angle + 0.05, cosAngle);
    }
  }

  float lightSurfaceDot = dot(toLight, fragWorldNormal);
  float shadow = 0.0;
  if(lightSurfaceDot > 0.0 && distAtten > 0.0 && spotFactor > 0.0) {
    shadow = compute_shadow_factor(fragWorldPos, fragWorldNormal, toLight);
  }

  pout.fragColor = float4(shadow, 0.0, 0.0, 1.0);
  return pout;
}
