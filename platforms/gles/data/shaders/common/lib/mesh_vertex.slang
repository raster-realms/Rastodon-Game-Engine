#pragma once
#include "common/lib/mesh_varyings.slang"
#include "common/lib/transform.slang"

// an old console's meshes (settings: rendering.retro_meshes): half its picture's
// size, 0 0: off
uniform float2 retro_grid;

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
  if (retro_grid.x > 0.5 && vout.clip.w > 1.5) { // (nearer ones are left, to be cut off at the screen's edge as ever)
    // on the nearest big pixel; and w 1, so that what is between the corners goes
    // evenly over the screen, not by how far off it is
    const float2 at = vout.clip.xy / vout.clip.w;
    vout.clip = float4(floor(at * retro_grid + 0.5) / retro_grid, vout.clip.z / vout.clip.w, 1.0);
  }
  return vout;
}
