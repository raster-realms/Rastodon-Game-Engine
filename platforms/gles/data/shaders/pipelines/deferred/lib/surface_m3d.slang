#pragma once
uniform Sampler2D texture0;
uniform float3 offset0;
uniform float3 scale0;
uniform float4 Kd;

float3 surface_sample_albedo(float2 pass_tex_coord)
{
  float2 matScaleFactor = scale0.xy;
  float2 matOffsetFactor =
    float2(0.5, 0.5) - matScaleFactor * 0.5 + float2(offset0.x, 1.0 - offset0.y);
  float2 scaledCoord = pass_tex_coord * matScaleFactor + matOffsetFactor;
  float3 tex = texture0.Sample(scaledCoord).rgb;
  return tex * Kd.rgb;
}
