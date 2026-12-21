#pragma once
struct BillboardVaryings
{
  float4 clip : SV_Position;
  float3 pass_wpos : PASS_WPOS;
  float2 pass_uv : PASS_UV;
  nointerpolation float4 pass_tint : PASS_TINT;
  nointerpolation int pass_is_font : PASS_IS_FONT;
  nointerpolation float4 pass_crown : PASS_CROWN; // a tree's: its shape (0: none), its middle, half its width and height (m)
  nointerpolation float3 pass_face : PASS_FACE;   // where an upright one looks
};
