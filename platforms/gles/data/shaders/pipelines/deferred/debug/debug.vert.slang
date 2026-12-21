// The lines and shapes of the debug draws. A vertex is one of the shape, or
// (transassoc) one of two points of its own.
#include "common/lib/transform.slang"
#include "pipelines/deferred/lib/debug_varyings.slang"

struct VertexIn
{
  [[vk::location(0)]] float3 pos : POS;
  [[vk::location(1)]] float transassoc : TRANSASSOC;
};

uniform float3 tr_pos;
uniform float3x3 tr_scl;
uniform float4 tr_rot;

uniform float4 clip_vec;
uniform float4 params;

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;

[shader("vertex")]
DebugVaryings main(VertexIn vin)
{
  // TODO: This needs to be reworked! Use only the tr_pos, tr_rot and tr_scale
  float4x4 transform = mat4_identity();
  constr_transform(transform, tr_pos, tr_rot, tr_scl);

  float4 at = float4(vin.pos, 1.0);
  if (vin.transassoc > -0.5) {
    const float4 point = int(vin.transassoc) == 0 ? clip_vec : params; // w its scale
    at = (float4(point.xyz, 0.0) + at) * point.w;
  }
  at = mul(at, transform);
  at /= at.w;

  DebugVaryings vout;
  vout.pass_world_pos = at.xyz;
  vout.clip = mul(float4(at.xyz, 1.0), mul(viewMatrix, projectionMatrix));
  return vout;
}
