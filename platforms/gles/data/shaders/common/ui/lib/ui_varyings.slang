#pragma once
struct UiVaryings
{
  float4 clip : SV_Position;
  float2 pass_tex_coord : PASS_TEX_COORD;
  nointerpolation int ui_draw_mode : UI_DRAW_MODE;
};
