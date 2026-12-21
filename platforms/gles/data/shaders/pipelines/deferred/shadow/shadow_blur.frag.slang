#include "common/lib/glsl.slang"

#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

uniform Sampler2D tex;
uniform Sampler2D tex_edge;
uniform Sampler2D screen_position;
uniform Sampler2D screen_normal;
uniform Sampler2D screen_depth;

uniform float4x4 viewMatrix;

uniform int axis;

static const float BLUR_RADIUS = 3.0;
static const float NORMAL_SIGMA = 0.18;
static const float DEPTH_SIGMA = 0.12;

float fetch_view_z(float2 uv)
{
  float3 worldPos = screen_position.Sample(uv).xyz;
  return max(-(mul(float4(worldPos, 1.0), viewMatrix)).z, 0.001);
}

float shadow_edge_factor(float2 uv, float centerS)
{
  float2 texSize = float2(texture_size(tex_edge));
  float2 px = 1.0 / texSize;
  float edge = 0.0;
  edge += abs(tex_edge.Sample(uv + float2(px.x, 0.0)).r - centerS);
  edge += abs(tex_edge.Sample(uv - float2(px.x, 0.0)).r - centerS);
  edge += abs(tex_edge.Sample(uv + float2(0.0, px.y)).r - centerS);
  edge += abs(tex_edge.Sample(uv - float2(0.0, px.y)).r - centerS);
  return clamp(edge * 12.0, 0.0, 1.0);
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  if(screen_depth.Sample(pin.pass_uv).r >= 0.9999) {
    pout.fragColor = float4(0.0, 0.0, 0.0, 1.0);
    return pout;
  }

  float centerHard = tex_edge.Sample(pin.pass_uv).r;
  float edge = shadow_edge_factor(pin.pass_uv, centerHard);

  if(edge < 0.05 && (centerHard <= 0.001 || centerHard >= 0.999)) {
    pout.fragColor = float4(centerHard, 0.0, 0.0, 1.0);
    return pout;
  }

  float3 centerN = normalize(screen_normal.Sample(pin.pass_uv).xyz);
  float centerZ = fetch_view_z(pin.pass_uv);
  float centerS = tex.Sample(pin.pass_uv).r;

  float2 p = 0.5 * (float2(1.0) + pin.pass_pos);
  float xs = (axis == 0) ? float(texture_size(tex).x) : float(texture_size(tex).y);
  float stepPx = 1.0 / xs;
  float sigmaSq = BLUR_RADIUS * BLUR_RADIUS * 0.15;

  float wSum = 1.0;
  float sSum = centerS;

  for(float i = -BLUR_RADIUS; i <= BLUR_RADIUS; i += 1.0) {
    if(i == 0.0) {
      continue;
    }

    float2 offset = (axis == 0) ? float2(i * stepPx, 0.0) : float2(0.0, i * stepPx);
    float2 sUV = p + offset;
    if(sUV.x < 0.0 || sUV.x > 1.0 || sUV.y < 0.0 || sUV.y > 1.0) {
      continue;
    }

    float3 sN = normalize(screen_normal.Sample(sUV).xyz);
    float sZ = fetch_view_z(sUV);
    float sS = tex.Sample(sUV).r;

    float nd = max(dot(centerN, sN), 0.0);
    float nw = exp(-((1.0 - nd) * (1.0 - nd)) / (2.0 * NORMAL_SIGMA * NORMAL_SIGMA));
    float dz = sZ - centerZ;
    float dw = exp(-(dz * dz) / (2.0 * DEPTH_SIGMA * DEPTH_SIGMA));
    float gw = exp(-(i * i) / (2.0 * sigmaSq));
    float w = nw * dw * gw;

    sSum += sS * w;
    wSum += w;
  }

  float blurred = sSum / wSum;
  float outS = lerp(centerS, blurred, max(edge, 0.2));
  pout.fragColor = float4(clamp(outS, 0.0, 1.0), 0.0, 0.0, 1.0);
  return pout;
}
