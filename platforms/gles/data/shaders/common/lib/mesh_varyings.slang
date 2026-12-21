#pragma once
// From the vertex shaders of meshes to the fragment shaders of their materials.
struct MeshVaryings
{
  float4 clip : SV_Position;
  float3 pass_world_pos : WORLD_POS;
  float3 pass_screen_pos : VIEW_POS; // seen from the camera
  float3 pass_world_normal : WORLD_NORMAL;
  float3 pass_world_tangent : WORLD_TANGENT;
  float3 pass_world_bitangent : WORLD_BITANGENT;
  float2 pass_tex_coord : TEX_COORD;
};
