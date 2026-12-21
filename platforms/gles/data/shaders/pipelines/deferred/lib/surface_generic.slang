#pragma once
uniform Sampler2D texture0;
uniform float4 Kd;

float3 surface_sample_albedo(float2 pass_tex_coord)
{
  float3 tex = texture0.Sample(pass_tex_coord).rgb;
  return tex * Kd.rgb;
}
