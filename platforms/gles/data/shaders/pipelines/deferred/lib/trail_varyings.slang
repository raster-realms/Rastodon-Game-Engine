#pragma once
struct TrailVaryings
{
  float4 clip : SV_Position;
  float pass_advancec : PASS_ADVANCEC;
  float3 pass_wpos : PASS_WPOS;
};
