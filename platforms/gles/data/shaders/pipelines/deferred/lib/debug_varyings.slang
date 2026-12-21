#pragma once
struct DebugVaryings
{
  float4 clip : SV_Position;
  float3 pass_world_pos : WORLD_POS;
};
