struct Varyings
{
  float4 clip : SV_Position;
};

struct VertexIn
{
  [[vk::location(0)]] float3 pos : POS;
  [[vk::location(1)]] float2 uv : UV;
};

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;
uniform float3 tr_pos;
uniform float4 tr_rot;
uniform float3x3 tr_scl;

float3 quat_mult_vec3(float3 v, float4 q)
{
  return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v);
}

[shader("vertex")]
Varyings main(VertexIn vin)
{
  Varyings vout = {};
  float3 local = mul(vin.pos, tr_scl);
  float3 world = quat_mult_vec3(local, tr_rot) + tr_pos;
  vout.clip = mul(mul(float4(world, 1.0), viewMatrix), projectionMatrix);
  return vout;
}
