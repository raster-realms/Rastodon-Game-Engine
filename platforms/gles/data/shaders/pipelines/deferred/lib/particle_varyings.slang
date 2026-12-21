#pragma once
struct ParticleVaryings
{
  float4 clip : SV_Position;
  float3 pass_wpos : PASS_WPOS;
  float2 pass_uv : PASS_UV;
  float pass_life : PASS_LIFE;
  nointerpolation int pass_tex : PASS_TEX; // texture slot, 0 none
};
