#pragma once
// The clouds of the whole sky in one picture: u round Z, v up from the horizon
// to the zenith, closer together near the horizon where clouds look small.

static const float SKY_MAP_CURVE = 0.65;

float2 skyMapUv(float3 dir, float rows)
{
  float u = atan2(dir.y, dir.x) * 0.15915494 + 0.5;
  float up = asin(clamp(dir.z, 0.0, 1.0)) * 0.63661977; // 0 horizon .. 1 zenith
  float v = pow(up, SKY_MAP_CURVE);
  return float2(u, clamp(v, 0.5 / rows, 1.0 - 0.5 / rows));
}

float3 skyMapDir(float2 uv)
{
  float a = (uv.x - 0.5) * 6.28318531;
  float e = pow(clamp(uv.y, 0.0, 1.0), 1.0 / SKY_MAP_CURVE) * 1.57079633;
  return float3(cos(a) * cos(e), sin(a) * cos(e), sin(e));
}
