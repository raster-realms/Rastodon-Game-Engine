#include "common/lib/glsl.slang"

#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

#include "common/lib/transform.slang"
#include "pipelines/deferred/lib/gi_probe_sh.slang"
#include "common/lib/random.slang"

uniform Sampler2D screen_position;
uniform Sampler2D screen_normal;
uniform Sampler2D screen_emission;
uniform Sampler2D screen_albedo;
uniform Sampler2D screen_depth;

uniform Sampler3D gi_probe_sh_volume;
uniform float3 gi_probe_bounds_min;
uniform float3 gi_probe_bounds_max;
uniform float3 gi_probe_dims;
uniform int gi_probe_enabled;
uniform int gi_probe_debug_show;
uniform float gi_energy_multiplier;
uniform float gi_reflection_mix;
uniform int gi_cascade_count;
uniform float gi_probe_tex_depth;
uniform float4 gi_cascade_z_offsets;
uniform float hbao_radius;
uniform float hbao_bias;
uniform float hbao_intensity;
uniform float hbao_contrast;
uniform float gi_ssao_mix;

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;
uniform float3 view_cam_pos;

uniform float t;
uniform float dt;

static const int   HBAO_NUM_DIRECTIONS = 8;
static const int   HBAO_NUM_STEPS      = 5;
static const float HBAO_MAX_SCREEN_R   = 0.14;
static const float PI                  = 3.14159265358979323846;

float3 fetch_view_pos(float2 uv)
{
  float3 worldPos = screen_position.Sample(uv).xyz;
  return (mul(float4(worldPos, 1.0), viewMatrix)).xyz;
}

float falloff(float distSq, float radiusSq)
{
  return clamp(1.0 - distSq / max(radiusSq, 1e-6), 0.0, 1.0);
}

float interleaved_gradient_noise(float2 fragCoord)
{
  return frac(52.9829189 * frac(dot(fragCoord, float2(0.06711056, 0.00583715))));
}

float hbao_direction(float2 uv,
                     float2 dir,
                     float jitter,
                     float3 originVS,
                     float3 normalVS,
                     float2 stepUV,
                     float radiusSq,
                     float bias)
{
  float maxContribution = 0.0;
  for (int s = 1; s <= HBAO_NUM_STEPS; ++s) {
    float stepFrac = (float(s) + jitter * 0.5) / float(HBAO_NUM_STEPS);
    float2 sampleUV = uv + dir * stepUV * stepFrac;
    if (sampleUV.x < 0.0 || sampleUV.x > 1.0 ||
        sampleUV.y < 0.0 || sampleUV.y > 1.0) {
      break;
    }

    float4 sampleTex = screen_position.Sample(sampleUV);
    if (sampleTex.w < 0.5) {
      continue; // a particle: casts no occlusion
    }
    float3 samplePosVS = (mul(float4(sampleTex.xyz, 1.0), viewMatrix)).xyz;
    float3 H = samplePosVS - originVS;
    float distSq = dot(H, H);
    if (distSq < 1e-6 || distSq > radiusSq) {
      continue;
    }

    float invDist = rsqrt(distSq);
    float horizonSin = dot(normalVS, H) * invDist;
    horizonSin = max(horizonSin - bias, 0.0);
    float contrib = horizonSin * falloff(distSq, radiusSq);
    if (contrib > maxContribution) {
      maxContribution = contrib;
    }
  }
  return maxContribution;
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  float depth = screen_depth.Sample(pin.pass_uv).r;
  float3 emissionColor = screen_emission.Sample(pin.pass_uv).xyz;

  if (depth >= 0.9999) {
    pout.fragColor = float4(emissionColor, 1.0);
    return pout;
  }

  float4 posTex = screen_position.Sample(pin.pass_uv);
  float3 worldPos = posTex.xyz;
  // particles (position w < 0.5) get no ambient occlusion
  bool skipAO = posTex.w < 0.5;
  float3 worldNormal = normalize(screen_normal.Sample(pin.pass_uv).xyz);
  float3 albedo = screen_albedo.Sample(pin.pass_uv).xyz;

  float3 originVS = (mul(float4(worldPos, 1.0), viewMatrix)).xyz;
  float3 normalVS = normalize((mul(float4(worldNormal, 0.0), viewMatrix)).xyz);

  float linearDepth = max(-originVS.z, 0.001);

  float2 screenSize = float2(texture_size(screen_position));
  float2 fragCoord  = pin.pass_uv * screenSize;

  float aoRadius = max(hbao_radius, 0.0);
  float aoRadiusSq = aoRadius * aoRadius;
  float screenRadiusUV = aoRadius * 0.6 * projectionMatrix[0][0] / linearDepth;
  screenRadiusUV = min(screenRadiusUV, HBAO_MAX_SCREEN_R);

  float ao = 0.0;
  if (!skipAO && aoRadius > 1e-4 && screenRadiusUV * screenSize.x >= 1.2) {
    float2 stepUV = float2(screenRadiusUV);
    float n0 = interleaved_gradient_noise(fragCoord);
    float n1 = interleaved_gradient_noise(fragCoord + float2(11.0, 17.0));
    float angleStep = 2.0 * PI / float(HBAO_NUM_DIRECTIONS);

    for (int d = 0; d < HBAO_NUM_DIRECTIONS; ++d) {
      float angle = (float(d) + n0) * angleStep;
      float2 dir = float2(cos(angle), sin(angle));
      ao += hbao_direction(
        pin.pass_uv, dir, n1, originVS, normalVS, stepUV, aoRadiusSq, hbao_bias);
    }
    ao /= float(HBAO_NUM_DIRECTIONS);
    ao = clamp(ao * hbao_intensity, 0.0, 1.0);
    ao = 1.0 - pow(1.0 - ao, max(hbao_contrast, 1e-4));
  }

  float occlusion = 1.0 - ao;

  const float ambientFactor = 0.03;
  float3 ambientTerm = albedo * ambientFactor;
  float3 directLit = max(emissionColor - ambientTerm, float3(0.0));

  float3 gi = float3(0.0);
  if (gi_probe_enabled != 0) {
    float zOff[4] = {gi_cascade_z_offsets.x,
                            gi_cascade_z_offsets.y,
                            gi_cascade_z_offsets.z,
                            gi_cascade_z_offsets.w};
    float3 probeGI = gi_sample_radiance_cascades(
      gi_probe_sh_volume,
      worldPos,
      worldNormal,
      gi_probe_bounds_min,
      gi_probe_bounds_max,
      gi_probe_dims,
      gi_probe_tex_depth,
      gi_cascade_count,
      zOff,
      gi_reflection_mix,
      view_cam_pos);
    gi = probeGI * gi_energy_multiplier * albedo;
    gi *= lerp(1.0, occlusion, clamp(gi_ssao_mix, 0.0, 1.0));
  }

  if (gi_probe_debug_show == 1) {
    pout.fragColor = float4(gi, 1.0);
    return pout;
  }

  float3 litColor = directLit * occlusion + ambientTerm * occlusion + gi;
  pout.fragColor = float4(litColor, 1.0);
  return pout;
}
