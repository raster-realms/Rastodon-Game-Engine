#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

uniform Sampler2D preview_tex;
uniform float overlay_alpha;
uniform int preview_mode;
uniform int preview_vis_mode;
uniform float preview_near;
uniform float preview_far;
uniform int preview_linear_depth;

float3 hsv2rgb(float3 c)
{
  float4 K = float4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
  float3 p = abs(frac(c.xxx + K.xyz) * 6.0 - K.www);
  return c.z * lerp(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}

float3 pick_id_to_color(float3 encoded_rgb)
{
  float oid = floor(encoded_rgb.r * 255.0 + 0.5) * 65536.0
            + floor(encoded_rgb.g * 255.0 + 0.5) * 256.0
            + floor(encoded_rgb.b * 255.0 + 0.5);
  if (oid < 0.5) {
    return float3(0.0);
  }
  float id = oid - 1.0;
  float hue = frac(id * 0.61803398875);
  return hsv2rgb(float3(hue, 0.78, 0.92));
}

float overlay_content_mask(float4 s)
{
  float luma = dot(s.rgb, float3(0.299, 0.587, 0.114));
  return clamp(max(s.a, luma), 0.0, 1.0);
}

float linearize_depth(float rawDepth, float nearZ, float farZ)
{
  return (2.0 * nearZ) / ((nearZ + farZ) - (rawDepth * (farZ - nearZ)));
}

float3 depth_to_color(float rawDepth, float nearZ, float farZ)
{
  if (rawDepth <= 0.0001) {
    return float3(0.0);
  }

  float norm = rawDepth;
  if (preview_linear_depth > 0 && farZ > nearZ) {
    float lin = linearize_depth(rawDepth, nearZ, farZ);
    norm = clamp((lin - nearZ) / (farZ - nearZ), 0.0, 1.0);
  }

  return hsv2rgb(float3((1.0 - norm) * 0.72, 0.85, norm > 0.001 ? 0.95 : 0.0));
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  float4 s = preview_tex.Sample(pin.pass_uv);
  bool overlay = preview_mode > 0;
  float a = overlay ? overlay_alpha : 1.0;

  if (preview_vis_mode == 2) {
    float3 col = pick_id_to_color(s.rgb);
    if (overlay) {
      a = overlay_alpha * step(1e-6, dot(col, col));
      pout.fragColor = float4(col * a, a);
    } else {
      pout.fragColor = float4(col, 1.0);
    }
    return pout;
  }

  if (preview_vis_mode == 1) {
    float3 col = depth_to_color(s.r, preview_near, preview_far);
    if (overlay) {
      a = overlay_alpha * step(0.001, s.r);
      pout.fragColor = float4(col * a, a);
    } else {
      pout.fragColor = float4(col, 1.0);
    }
    return pout;
  }

  if (overlay) {
    a = overlay_alpha * overlay_content_mask(s);
    pout.fragColor = float4(s.rgb * a, a);
  } else {
    pout.fragColor = float4(s.rgb, 1.0);
  }
  return pout;
}
