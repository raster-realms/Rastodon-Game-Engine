#pragma once
// Debug-buffer alpha encoding (must match between g-buffer writers and compose).
//   >= 0.99  selection fill markers
//   0.12-0.99  interactive debug wires (alpha is blend weight)
//   0.05-0.09  colored decorative overlays (splines, gizmos; alpha is tag only)
//   0.02-0.05  grid decorative overlays (alpha is tag only)

static const float DEBUG_ALPHA_GRID = 0.04;
static const float DEBUG_ALPHA_DECORATIVE = 0.06;
static const float DEBUG_ALPHA_WIRE_MIN = 0.12;
static const float DEBUG_ALPHA_SELECTION = 0.99;
static const float DEBUG_GRID_BLEND = 0.42;
static const float DEBUG_DECORATIVE_BLEND = 0.45;

bool debug_is_grid_overlay(float4 colDebug)
{
  return colDebug.a > 0.02 && colDebug.a < 0.05;
}

bool debug_is_decorative_overlay(float4 colDebug)
{
  return colDebug.a >= 0.05 && colDebug.a < 0.09;
}

bool debug_is_wire_overlay(float4 colDebug)
{
  return colDebug.a >= DEBUG_ALPHA_WIRE_MIN &&
         colDebug.a < DEBUG_ALPHA_SELECTION;
}

float3 debug_apply_grid_overlay(float3 outColor, float3 lineColor)
{
  return lerp(outColor, lineColor, DEBUG_GRID_BLEND);
}

float3 debug_apply_decorative_overlay(float3 outColor, float3 lineColor)
{
  return lerp(outColor, lineColor, DEBUG_DECORATIVE_BLEND);
}

float3 debug_apply_wire_overlay(float3 outColor, float3 lineColor, float alpha)
{
  return lerp(outColor, lineColor, alpha);
}

bool debug_is_contour_overlay(float4 colDebug)
{
  return colDebug.a > 0.02 && colDebug.a < DEBUG_ALPHA_SELECTION;
}
