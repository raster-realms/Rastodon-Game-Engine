#include "pipelines/deferred/lib/trail_varyings.slang"

struct VertexIn
{
  [[vk::location(0)]] float bcentr : BCENTR;
  [[vk::location(1)]] float transassoc : TRANSASSOC;
  [[vk::location(2)]] float texoff : TEXOFF;
};

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;
uniform float2 viewport;

uniform float4x4 transforms[8];

uniform float total_p;
uniform float width;

static float pi = 3.141592653589793;

float4 transform(float3 coord) {
  return mul(mul(float4(coord, 1.0), viewMatrix), projectionMatrix);
}

float2 project(float4 device) {
  float3 device_normal = device.xyz / device.w;
  float2 clip_pos = (device_normal * 0.5 + 0.5).xy;
  return clip_pos * viewport;
}

float4 unproject(float2 screen, float z, float w) {
  float2 clip_pos = screen / viewport;
  float2 device_normal = clip_pos * 2.0 - 1.0;
  return float4(device_normal * w, z, w);
}

[shader("vertex")]
TrailVaryings main(VertexIn vin)
{
  TrailVaryings vout = {};
  float4 duro_curr = float4(0.0, 0.0, 0.0, 1.0);
  float2 normal = float2(0.0, 1.0);

  if (vin.transassoc > -1.0) {
    float4x4 transf_ = transforms[int(vin.transassoc)];
    duro_curr = float4(transf_[3][0], transf_[3][1], transf_[3][2], 1.0);
    float4x4 view_no_trans = viewMatrix;
    view_no_trans[3][0] = view_no_trans[3][1] = view_no_trans[3][2] = 0.0;
    float4 duro_normal = float4(transf_[0][0], transf_[0][1], transf_[0][2], 1.0);
    normal = normalize((mul(mul(duro_normal, view_no_trans), projectionMatrix)).xy) * vin.bcentr;
  } else {
    vout.clip = float4(0.0, 0.0, 0.0, 0.0);
    vout.pass_wpos = vout.clip.xyz;
    return vout;
  }

  float4 dCurrent = transform(duro_curr.xyz);
  float2 sCurrent = project(dCurrent);

  float2 texcoord = float2(vin.texoff * 0.7, width * 0.5 + 0.5);
  float2 pos = sCurrent + normal * width / dCurrent.z;

  vout.pass_advancec = vin.transassoc / total_p;
  vout.pass_wpos = duro_curr.xyz;

  vout.clip = unproject(pos, dCurrent.z, dCurrent.w);
  return vout;
}
