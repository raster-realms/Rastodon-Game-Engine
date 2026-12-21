// A mesh in a pose of its skeleton, only where it is (for shadows).
// variant: IS_INSTANCED GPU_SKIN_TEXTURE GPU_SKIN_PALETTE_INSTANCED
#include "common/lib/mesh_vertex.slang"
#include "common/lib/skinning.slang"

struct VertexIn
{
  [[vk::location(0)]] float3 pos : POS;
  [[vk::location(4)]] float3 jointIndices : JOINT_INDICES;
  [[vk::location(5)]] float3 jointWeights : JOINT_WEIGHTS;

#ifdef IS_INSTANCED
  [[vk::location(7)]] float3 tr_pos : TR_POS;
  [[vk::location(8)]] float3 tr_scl0 : TR_SCL0;
  [[vk::location(9)]] float3 tr_scl1 : TR_SCL1;
  [[vk::location(10)]] float3 tr_scl2 : TR_SCL2;
  [[vk::location(11)]] float4 tr_rot : TR_ROT;
  [[vk::location(12)]] float4 clipvec : CLIPVEC;
  [[vk::location(13)]] float4 params : PARAMS;
#endif
};

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;

#ifndef IS_INSTANCED
uniform float3 tr_pos;
uniform float3x3 tr_scl;
uniform float4 tr_rot;
uniform float4 params;
#endif

// where the mesh is: from its instance, or the uniforms
Placement placement(VertexIn vin)
{
  Placement at;
#ifdef IS_INSTANCED
  at.pos = vin.tr_pos;
  at.scl = float3x3(vin.tr_scl0, vin.tr_scl1, vin.tr_scl2);
  at.rot = vin.tr_rot;
#else
  at.pos = tr_pos;
  at.scl = tr_scl;
  at.rot = tr_rot;
#endif
  return at;
}

struct DepthVaryings
{
  float4 clip : SV_Position;
};

[shader("vertex")]
DepthVaryings main(VertexIn vin)
{
#ifdef IS_INSTANCED
  const float4 anim = vin.params;
#else
  const float4 anim = params;
#endif
#ifdef GPU_SKIN_PALETTE_INSTANCED
  set_skin_palette_row(anim.z);
#else
  set_skin_anim_params(anim.x, anim.y);
#endif

  const float4 pos = place(skin_vector(float4(vin.pos, 1.0), vin.jointIndices, vin.jointWeights), placement(vin));
  DepthVaryings vout;
  vout.clip = mul(mul(float4(pos.xyz / pos.w, 1.0), viewMatrix), projectionMatrix);
  return vout;
}
