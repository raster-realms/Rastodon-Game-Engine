#pragma once
#include "common/lib/mesh_varyings.slang"
#include "common/lib/transform.slang"

struct Placement
{
  float3 pos;
  float3x3 scl;
  float4 rot;
};

float4 place(float4 pos, Placement at)
{
  pos.xyz = mul(at.scl, pos.xyz);
  pos.xyz = quatMultVec3(pos.xyz, at.rot);
  pos.xyz += at.pos;
  return pos;
}

// a vertex of a mesh (or of its skinned pose) in the world and on the screen
MeshVaryings mesh_vertex(
  float4 pos, float4 normal, float3 tangent, float2 tex_coord, Placement at, float4x4 view, float4x4 projection)
{
  const float4 wpos = place(pos, at);
  const float3 wnorm = quatMultVec3(normal.xyz, at.rot);
  const float3 wtang = quatMultVec3(tangent, at.rot);

  MeshVaryings vout;
  vout.pass_world_pos = wpos.xyz / wpos.w;
  vout.pass_world_normal = normalize(wnorm / normal.w);
  vout.pass_world_tangent = wtang;
  vout.pass_world_bitangent = cross(vout.pass_world_normal, wtang);
  vout.pass_tex_coord = tex_coord;
  const float4 seen = mul(float4(vout.pass_world_pos, 1.0), view);
  vout.pass_screen_pos = seen.xyz / seen.w;
  vout.clip = mul(float4(vout.pass_world_pos, 1.0), mul(view, projection));
  return vout;
}
