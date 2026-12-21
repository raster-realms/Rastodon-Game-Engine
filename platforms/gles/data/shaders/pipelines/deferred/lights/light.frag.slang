#include "common/lib/glsl.slang"

#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragEmission : SV_Target0;
};

uniform Sampler2D screen_position;
uniform Sampler2D screen_normal;
uniform Sampler2D screen_emission;
uniform Sampler2D screen_depth;

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;

uniform float3 light_pos;
uniform float3 light_dir;
uniform Sampler2D light_shadowmap;
uniform Sampler2D light_shadowmap_dynamic;
uniform Sampler2D light_projection_mask;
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
uniform int use_projection_mask;
uniform int use_dynamic_shadow;
uniform int omni_shadow_baked;
uniform int static_shadow_baked;
uniform int cast_shadows;
uniform Sampler2D light_shadow_mask;
uniform int use_blurred_shadow;
uniform float lambert_scale;
uniform float ambient_light;

uniform int num_lights;

static const float2 cPoissonDisk16[16] = {
  float2(-0.94201624, -0.39906216),
  float2( 0.94558609, -0.76890725),
  float2(-0.09418410, -0.92938870),
  float2( 0.34495938,  0.29387760),
  float2(-0.91588581,  0.45771432),
  float2(-0.81544232, -0.87912464),
  float2(-0.38277543,  0.27676845),
  float2( 0.97484398,  0.75648379),
  float2( 0.44323325, -0.97511554),
  float2( 0.53742981, -0.47373420),
  float2(-0.26496911, -0.41893023),
  float2( 0.79197514,  0.19090188),
  float2(-0.24188840,  0.99706507),
  float2(-0.81409955,  0.91437590),
  float2( 0.19984126,  0.78641367),
  float2( 0.14383161, -0.14100790)
};

float ign_noise(float2 fragCoord)
{
  return frac(52.9829189 * frac(dot(fragCoord, float2(0.06711056, 0.00583715))));
}

float2x2 random_rotation(float2 fragCoord)
{
  float a = ign_noise(fragCoord) * 6.2831853;
  float c = cos(a);
  float s = sin(a);
  return float2x2(c, -s, s, c);
}

float slope_scaled_bias(float3 N, float3 L, float minBias, float maxBias)
{
  float ndl = clamp(dot(N, L), 0.0, 1.0);
  float slope = sqrt(max(1.0 - ndl * ndl, 0.0)) / max(ndl, 0.1);
  return clamp(minBias + maxBias * slope, minBias, maxBias * 2.0);
}

float sample_directional_shadow(ScreenVaryings pin, float3 fragWorldPos, Sampler2D shadowMap,
                                float3 N, float3 L, int infiniteLight)
{
  float4 fragPosLightSpace = mul(float4(fragWorldPos, 1.0), light_projection_view);
  float3 lightSpace = fragPosLightSpace.xyz / fragPosLightSpace.w;

  if(any(lightSpace < float3(-1.0)) ||
     any(lightSpace > float3(1.0))) {
    return (infiniteLight != 0) ? 0.0 : 1.0;
  }

  float3 ndc = lightSpace * 0.5 + 0.5;
  float currentDepth = ndc.z;
  float2 uv = ndc.xy;
  float2 texelSize = 1.0 / float2(texture_size(shadowMap));

  float bias = slope_scaled_bias(N, L, 0.00005, 0.0004);
  float2x2 rot = random_rotation(pin.clip.xy);
  float radius = 1.25;

  float shadow = 0.0;
  for(int i = 0; i < 16; ++i) {
    float2 offset = mul(cPoissonDisk16[i], rot) * texelSize * radius;
    float2 sUV = clamp(uv + offset, 0.5 * texelSize, 1.0 - 0.5 * texelSize);
    float closestDepth = shadowMap.Sample(sUV).r;
    shadow += (currentDepth - bias > closestDepth) ? 1.0 : 0.0;
  }
  return shadow / 16.0;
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

float sample_omni_shadow_map(ScreenVaryings pin, float3 fragWorldPos, Sampler2D shadowMap, float3 N, float3 L)
{
  float3 toFrag = fragWorldPos - light_pos;
  float dist = length(toFrag);
  if(dist > light_range) {
    return 0.0;
  }
  if(dist < 1e-4) {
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

  float2 atlasSize = float2(texture_size(shadowMap));
  float2 texelSize = 1.0 / atlasSize;

  float ccF = 6.0;
  float tileUMin = float(face) / ccF;
  float tileUMax = (float(face) + 1.0) / ccF;
  float2 uv = float2((float(face) + ndc.x) / ccF, ndc.y);

  float bias = slope_scaled_bias(N, L, 0.00003, 0.0003);
  float2x2 rot = random_rotation(pin.clip.xy);
  float radius = 1.0;

  float shadow = 0.0;
  for(int i = 0; i < 16; ++i) {
    float2 offset = mul(cPoissonDisk16[i], rot) * texelSize * radius;
    float2 sUV = uv + offset;
    sUV.x = clamp(sUV.x, tileUMin + 0.5 * texelSize.x, tileUMax - 0.5 * texelSize.x);
    sUV.y = clamp(sUV.y, 0.5 * texelSize.y, 1.0 - 0.5 * texelSize.y);
    float closestDepth = shadowMap.Sample(sUV).r;
    shadow += (currentDepth - bias > closestDepth) ? 1.0 : 0.0;
  }
  return shadow / 16.0;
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
  } else {
    ci = cc - 1;
  }
  return clamp(ci, 0, cc - 1);
}

static const float SUN_CASCADE_TRANSITION_REGION = 0.15;
static const float SUN_CASCADE_PROJ_MARGIN = 0.02;

float sun_pcf_radius(int ci)
{
  if(ci <= 0) {
    return 0.55;
  }
  if(ci == 1) {
    return 0.72;
  }
  if(ci == 2) {
    return 0.95;
  }
  return 1.45;
}

float sun_normal_offset_world(int ci)
{
  if(ci <= 0) {
    return 0.02;
  }
  if(ci == 1) {
    return 0.05;
  }
  if(ci == 2) {
    return 0.12;
  }
  return 0.25;
}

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

float sun_cascade_margin_distance(int ci, float3 fragWorldPos, float3 N, float3 L)
{
  float3 Nn = normalize(N);
  float ndl = clamp(dot(Nn, normalize(L)), 0.0, 1.0);
  float3 samplePos = fragWorldPos + Nn * (sun_normal_offset_world(ci) * ndl);
  float4 lsp = mul(float4(samplePos, 1.0), sun_cascade_matrix(ci));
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

float2 compute_receiver_plane_depth_bias(float3 ddx, float3 ddy)
{
  float2 biasUV;
  biasUV.x = ddy.y * ddx.z - ddx.y * ddy.z;
  biasUV.y = -ddy.x * ddx.z + ddx.x * ddy.z;
  float det = ddx.x * ddy.y - ddx.y * ddy.x;
  biasUV /= sign(det) * max(abs(det), 1e-10);
  return biasUV;
}

float sample_sun_cascade_at_pcf(ScreenVaryings pin, int ci,
                                float3 fragWorldPos,
                                Sampler2D shadowMap,
                                float3 N,
                                float3 L)
{
  int cc = max(sun_cascade_count, 1);
  ci = clamp(ci, 0, cc - 1);

  float3 Nn = normalize(N);
  float ndl = clamp(dot(Nn, normalize(L)), 0.0, 1.0);
  float3 samplePos = fragWorldPos + Nn * (sun_normal_offset_world(ci) * ndl);

  float4 lsp = mul(float4(samplePos, 1.0), sun_cascade_matrix(ci));
  float3 ls = lsp.xyz / lsp.w;
  if(any(ls < float3(-1.0)) || any(ls > float3(1.0))) {
    return 0.0;
  }
  float3 ndc = ls * 0.5 + 0.5;
  float currentDepth = ndc.z;
  float2 atlasSize = float2(texture_size(shadowMap));
  float ccF = float(cc);
  float2 tileSize = float2(atlasSize.x / ccF, atlasSize.y);
  float2 texelSize = 1.0 / tileSize;

  float tileUMin = float(ci) / ccF;
  float tileUMax = (float(ci) + 1.0) / ccF;
  float2 uv = float2((float(ci) + ndc.x) / ccF, ndc.y);

  float cascadeBaseBias[4] = {0.00025, 0.00050, 0.00100, 0.00200};
  float bb = cascadeBaseBias[clamp(ci, 0, 3)];
  float slopeBias = slope_scaled_bias(Nn, L, bb, bb * 1.5);
  float fixedBias = bb * 0.5;

  float3 uvd = float3(uv, currentDepth);
  float2 planeBias = compute_receiver_plane_depth_bias(ddx(uvd), ddy(uvd));
  float planeBiasClamp = bb * 8.0;
  planeBias = clamp(planeBias, float2(-planeBiasClamp), float2(planeBiasClamp));

  float2x2 rot = random_rotation(pin.clip.xy);
  float radius = sun_pcf_radius(ci);

  float shadow = 0.0;
  for(int i = 0; i < 24; ++i) {
    float2 disk = cPoissonDisk16[i % 16];
    if(i >= 16) {
      disk = float2(disk.y, -disk.x) * 0.72;
    }
    float2 offset = mul(disk, rot) * texelSize * radius;
    float2 sUV = uv + offset;
    sUV.x = clamp(sUV.x, tileUMin + 0.5 * texelSize.x, tileUMax - 0.5 * texelSize.x);
    sUV.y = clamp(sUV.y, 0.5 * texelSize.y, 1.0 - 0.5 * texelSize.y);
    float tapDepth = max(currentDepth + dot(offset, planeBias) - slopeBias - fixedBias, 1e-5);
    float closestDepth = shadowMap.Sample(sUV).r;
    shadow += (tapDepth > closestDepth) ? 1.0 : 0.0;
  }
  return smoothstep(0.04, 0.96, shadow / 24.0);
}

float sample_sun_csm_shadow(ScreenVaryings pin, float3 fragWorldPos, Sampler2D shadowMap, float3 N, float3 L)
{
  int cc = max(sun_cascade_count, 1);
  float cascadeMargin = 0.0;
  int ci = sun_find_cascade(fragWorldPos, cc, cascadeMargin);
  float viewDepth = -(mul(float4(fragWorldPos, 1.0), viewMatrix)).z;
  float shadow = sample_sun_cascade_at_pcf(pin, ci, fragWorldPos, shadowMap, N, L);

  if(ci + 1 < cc) {
    float blend = sun_next_cascade_blend_amount(ci, viewDepth, cascadeMargin);
    if(blend > 0.001) {
      float nextMargin = sun_cascade_margin_distance(ci + 1, fragWorldPos, N, L);
      blend *= clamp(nextMargin / SUN_CASCADE_PROJ_MARGIN, 0.0, 1.0);
      if(blend > 0.001) {
        float nextShadow = sample_sun_cascade_at_pcf(pin, ci + 1, fragWorldPos, shadowMap, N, L);
        shadow = lerp(shadow, nextShadow, blend);
      }
    }
  }

  return shadow;
}

// the sun's baked world map: 16 rotated taps around the texel
float sample_sun_world_shadow(ScreenVaryings pin, float3 fragWorldPos, float3 N, float3 L)
{
  float3 Nn = normalize(N);
  float ndl = clamp(dot(Nn, normalize(L)), 0.0, 1.0);
  float2 mapSize = float2(texture_size(light_shadowmap));
  float2 texelSize = 1.0 / mapSize;
  // a texel's width in metres (the map is square): offset along the normal
  // by about that, against acne on the coarse map
  float3 row0 = float3(light_sun_world_projview[0][0], light_sun_world_projview[1][0], light_sun_world_projview[2][0]);
  float texelWorld = 2.0 / max(length(row0), 1e-6) / mapSize.x;
  float3 samplePos = fragWorldPos + Nn * (texelWorld * 1.5 * (1.0 - ndl * 0.5));
  float4 lsp = mul(float4(samplePos, 1.0), light_sun_world_projview);
  float3 ls = lsp.xyz / lsp.w;
  if(any(ls < float3(-1.0)) || any(ls > float3(1.0))) {
    return 0.0;
  }
  float3 ndc = ls * 0.5 + 0.5;
  float bias = slope_scaled_bias(Nn, L, 0.00004, 0.0002);
  float2x2 rot = random_rotation(pin.clip.xy);
  float shadow = 0.0;
  for(int i = 0; i < 16; ++i) {
    float2 sUV = clamp(ndc.xy + mul(cPoissonDisk16[i], rot) * texelSize * 1.2, 0.5 * texelSize, 1.0 - 0.5 * texelSize);
    shadow += (ndc.z - bias > light_shadowmap.Sample(sUV).r) ? 1.0 : 0.0;
  }
  return smoothstep(0.04, 0.96, shadow / 16.0);
}

// the live cascades, near to far, over the baked world map
float sample_sun_world_csm_shadow(ScreenVaryings pin, float3 fragWorldPos, float3 N, float3 L)
{
  float live = sample_sun_csm_shadow(pin, fragWorldPos, light_shadowmap_dynamic, N, L);
  if(live >= 0.999) {
    return live;
  }
  return max(live, sample_sun_world_shadow(pin, fragWorldPos, N, L));
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  float3 emissionColor = screen_emission.Sample(pin.pass_uv).xyz;
  float depth = screen_depth.Sample(pin.pass_uv).r;
  if(depth >= 1.0) {
    pout.fragEmission = float4(emissionColor, 1.0);
    return pout;
  }

  float3 fragWorldPos = screen_position.Sample(pin.pass_uv).xyz;
  float3 N = screen_normal.Sample(pin.pass_uv).xyz;
  float nLen2 = dot(N, N);
  if(nLen2 < 1e-8) {
    pout.fragEmission = float4(emissionColor, 1.0);
    return pout;
  }
  float3 fragWorldNormal = normalize(N);

  if(light_col_pow.w <= 0.0) {
    pout.fragEmission = float4(emissionColor.xyz, 1.0);
    return pout;
  }

  float3 toLight;
  float distAtten = 1.0;
  float spotFactor = 1.0;

  if(light_type == 0) {
    toLight = normalize(-light_dir);
    distAtten = 1.0;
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
  float lightIntensity = light_col_pow.w * distAtten * spotFactor;
  float lightIllum = 0.0;

  if(lightIntensity > 0.0 && distAtten > 0.0 && spotFactor > 0.0) {
    float ndotl = max(lightSurfaceDot, 0.0);
    float diffuse = lerp(1.0, ndotl, clamp(lambert_scale, 0.0, 1.0));
    diffuse = max(diffuse, clamp(ambient_light, 0.0, 1.0));
    lightIllum = lightIntensity * diffuse;

    if(use_projection_mask > 0) {
      float4 fragPosLightSpace = mul(float4(fragWorldPos, 1.0), light_projection_view);
      fragPosLightSpace /= fragPosLightSpace.w;
      float2 maskUV = fragPosLightSpace.xy * 0.5 + 0.5;
      lightIllum *= light_projection_mask.Sample(maskUV).r;
    }

    int useShadow = 0;
    if(light_type == 3) {
      useShadow = (omni_shadow_baked > 0) ? 1 : 0;
    } else {
      useShadow = (static_shadow_baked > 0 && cast_shadows > 0) ? 1 : 0;
    }

    if(useShadow != 0) {
      float lightShadow = 0.0;
      if(use_blurred_shadow > 0) {
        lightShadow = light_shadow_mask.Sample(pin.pass_uv).r;
      } else {
        int infiniteLight = (light_type == 0) ? 1 : 0;
        if(light_type == 0 && sun_world_static > 0) {
          lightShadow = sample_sun_world_csm_shadow(pin, fragWorldPos, fragWorldNormal, toLight);
        } else if(light_type == 3) {
          lightShadow = sample_omni_shadow_map(pin, fragWorldPos, light_shadowmap, fragWorldNormal, toLight);
        } else if(light_type == 0) {
          lightShadow = sample_sun_csm_shadow(pin, fragWorldPos, light_shadowmap, fragWorldNormal, toLight);
        } else {
          lightShadow = sample_directional_shadow(pin, fragWorldPos, light_shadowmap, fragWorldNormal, toLight, infiniteLight);
        }

        if(use_dynamic_shadow > 0 && !(light_type == 0 && sun_world_static > 0)) {
          float dynShadow = 0.0;
          if(light_type == 3) {
            dynShadow = sample_omni_shadow_map(pin, fragWorldPos, light_shadowmap_dynamic, fragWorldNormal, toLight);
          } else if(light_type == 0) {
            dynShadow = sample_sun_csm_shadow(pin, fragWorldPos, light_shadowmap_dynamic, fragWorldNormal, toLight);
          } else {
            dynShadow = sample_directional_shadow(pin, fragWorldPos, light_shadowmap_dynamic, fragWorldNormal, toLight, infiniteLight);
          }
          lightShadow = max(lightShadow, dynShadow);
        }
      }

      lightIllum = max(lightIllum * (1.0 - clamp(lightShadow, 0.0, 1.0)), 0.0);
    }
  }

  pout.fragEmission = float4(emissionColor.xyz + light_col_pow.xyz * lightIllum, 1.0);
  return pout;
}
