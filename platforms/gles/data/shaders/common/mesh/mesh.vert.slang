// A mesh.
// variant: IS_INSTANCED
#include "common/lib/mesh_vertex.slang"

struct VertexIn
{
  [[vk::location(0)]] float3 pos : POS;
  [[vk::location(1)]] float2 texCoord : TEX_COORD;
  [[vk::location(2)]] float3 normal : NORMAL;
  [[vk::location(3)]] float3 tangent : TANGENT;

#ifdef IS_INSTANCED
  [[vk::location(5)]] float3 tr_pos : TR_POS;
  [[vk::location(6)]] float3 tr_scl0 : TR_SCL0;
  [[vk::location(7)]] float3 tr_scl1 : TR_SCL1;
  [[vk::location(8)]] float3 tr_scl2 : TR_SCL2;
  [[vk::location(9)]] float4 tr_rot : TR_ROT;
  [[vk::location(10)]] float4 clipvec : CLIPVEC;
  [[vk::location(11)]] float4 params : PARAMS;
#endif
};

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;

#ifndef IS_INSTANCED
uniform float3 tr_pos;
uniform float3x3 tr_scl;
uniform float4 tr_rot;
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

[shader("vertex")]
MeshVaryings main(VertexIn vin)
{
  return mesh_vertex(float4(vin.pos, 1.0), float4(vin.normal, 1.0), vin.tangent, vin.texCoord, placement(vin), viewMatrix, projectionMatrix);
}
