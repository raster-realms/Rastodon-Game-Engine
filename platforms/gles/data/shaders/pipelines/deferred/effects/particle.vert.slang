#include "pipelines/deferred/lib/particle_varyings.slang"

struct VertexIn
{
  [[vk::location(0)]] float3 pos : POS;
  uint instance : SV_InstanceID;
};

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;
uniform float4x4 camface_trans;
uniform Sampler2D uPosLife;
uniform Sampler2D uVelRot;
uniform Sampler2D uExtra;
uniform int texWidth;

[shader("vertex")]
ParticleVaryings main(VertexIn vin)
{
  ParticleVaryings vout = {};
  int id = int(vin.instance);
  int w = max(texWidth, 1);
  int2 coord = int2(id % w, id / w);
  float4 pl = uPosLife.Load(int3(coord, 0));
  float4 vr = uVelRot.Load(int3(coord, 0));
  float4 ex = uExtra.Load(int3(coord, 0));
  if (pl.w <= 0.0) {
    vout.pass_wpos = float3(0.0);
    vout.pass_uv = float2(0.0);
    vout.pass_life = 0.0;
    vout.pass_tex = 0;
    vout.clip = float4(2.0, 2.0, 2.0, 1.0);
    return vout;
  }

  float rot = vr.w;
  float2 halfSize = float2(max(ex.y, 0.01), max(ex.z, 0.01));
  float c = cos(rot);
  float s = sin(rot);
  float2 lp = float2(vin.pos.x * halfSize.x, vin.pos.y * halfSize.y);
  float2 rp = float2(lp.x * c - lp.y * s, lp.x * s + lp.y * c);
  float3 pass_pos_nc = (mul(float4(rp.x, rp.y, 0.0, 1.0), camface_trans)).xyz;
  pass_pos_nc += pl.xyz;
  vout.pass_wpos = pass_pos_nc;
  vout.pass_uv = float2(vin.pos.x / 2.0 + 0.5, vin.pos.y / 2.0 + 0.5);
  vout.pass_life = pl.w;
  vout.pass_tex = int(ex.w + 0.5);
  vout.clip = mul(mul(float4(vout.pass_wpos, 1.0), viewMatrix), projectionMatrix);
  return vout;
}
