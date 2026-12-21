#pragma once
struct ScreenVaryings
{
  float4 clip : SV_Position;
  float2 pass_pos : PASS_POS;
  float2 pass_uv : PASS_UV;
};
