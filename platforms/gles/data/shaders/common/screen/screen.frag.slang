#include "common/lib/glsl.slang"
#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

uniform Sampler2D screen_color;
// an old console's picture: big pixels, x across and y down (0: off), over
// the middle z of the screen's width (black bars beside it)
uniform float4 retro;
// the picture blurred: how far it reaches, across and down (0: sharp); z how
// much it is darkened
uniform float4 blur;
// what is nearer to the camera (xyz) than w stays sharp and bright (0: nothing)
uniform float4 front;
uniform Sampler2D screen_position;
// the picture's colour tone (engine settings, picture_tone)
uniform float4 tone_levels;  // brightness, contrast, saturation, blacks
uniform float4 tone_colour;  // warmth, tint, vignette, steps of a colour
uniform float4 tone_shadows; // a colour for the dark
uniform float4 tone_lights;  // and for the light

// a 4 by 4 pattern, 0 to 1, that hides the steps between few colours
float ditherAt(float2 cell)
{
  float2 p = floor(fmod(cell, 4.0));
  float2 hi = floor(p / 2.0), lo = p - hi * 2.0;
  float a = fmod(2.0 * lo.x + 3.0 * lo.y, 4.0);
  float b = fmod(2.0 * hi.x + 3.0 * hi.y, 4.0);
  return (4.0 * a + b + 0.5) / 16.0;
}

float3 toned(float3 c, float2 uv, float2 cell)
{
  const float3 LUMA = float3(0.299, 0.587, 0.114);
  c *= tone_levels.x;
  float3 gain = float3(1.0 + 0.22 * tone_colour.x + 0.10 * tone_colour.y, 1.0 + 0.04 * tone_colour.x - 0.12 * tone_colour.y,
                       1.0 - 0.28 * tone_colour.x + 0.10 * tone_colour.y);
  float was = dot(c, LUMA);
  c *= gain;
  c *= was / max(dot(c, LUMA), 1e-4); // (as bright as it was)
  c = (c - 0.45) * tone_levels.y + 0.45;
  float l = clamp(dot(c, LUMA), 0.0, 1.0);
  c = l + (c - l) * tone_levels.z;
  c += tone_shadows.xyz * (1.0 - l) * (1.0 - l) + tone_lights.xyz * l * l;
  c = clamp(c, 0.0, 1.0);
  c = tone_levels.w + c * (1.0 - tone_levels.w);
  float2 out2 = (uv - 0.5) * 1.414;
  c *= 1.0 - tone_colour.z * smoothstep(0.25, 1.0, dot(out2, out2));
  if (tone_colour.w > 1.5) {
    float n = tone_colour.w - 1.0;
    c = floor(c * n + ditherAt(cell)) / n;
  }
  return c;
}

bool inFront(float2 uv)
{
  if (front.w <= 0.0) {
    return false;
  }
  float4 p = screen_position.SampleLevel(uv, 0.0);
  return dot(p.xyz, p.xyz) > 0.0 && distance(p.xyz, front.xyz) < front.w;
}

// how much of what is round uv is in front: its edge, softened
float frontShare(float2 uv)
{
  if (front.w <= 0.0) {
    return 0.0;
  }
  float2 px = 0.5 / float2(texture_size(screen_position));
  return 0.25 * (float(inFront(uv + float2(px.x, px.y))) + float(inFront(uv + float2(-px.x, px.y))) +
                 float(inFront(uv + float2(px.x, -px.y))) + float(inFront(uv - float2(px.x, px.y))));
}

// the picture at uv, or the mean of it round there (points on a spiral, the
// middle ones counting more), without what is in front
float3 pictureAt(float2 uv)
{
  float share = frontShare(uv);
  if (blur.y <= 0.0 || share >= 1.0) {
    return screen_color.Sample(uv).xyz * lerp(1.0 - blur.z, 1.0, share);
  }
  const int N = 48;
  float3 sum = float3(0.0);
  float all = 0.0;
  for (int i = 0; i < N; ++i) {
    float r = sqrt((float(i) + 0.5) / float(N));
    float a = float(i) * 2.39996;
    float w = exp(-2.0 * r * r);
    float2 at = clamp(uv + float2(cos(a), sin(a)) * r * blur.xy, float2(0.001), float2(0.999));
    if (inFront(at)) {
      continue;
    }
    sum += screen_color.Sample(at).xyz * w;
    all += w;
  }
  float3 behind = all > 0.0 ? sum / all : screen_color.Sample(uv).xyz;
  return lerp(behind * (1.0 - blur.z), screen_color.Sample(uv).xyz, share);
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  float2 uv = pin.pass_uv;
  float2 cell = pin.clip.xy;
  if (retro.x > 0.5 && retro.y > 0.5) {
    float fill = clamp(retro.z, 0.05, 1.0);
    float u = (uv.x - 0.5) / fill + 0.5;
    if (u < 0.0 || u > 1.0) {
      pout.fragColor = float4(0.0, 0.0, 0.0, 1.0);
      return pout;
    }
    // (each big pixel the colour at its middle: no smoothing, as it was)
    cell = floor(float2(u, uv.y) * retro.xy);
    float2 mid = (cell + 0.5) / retro.xy;
    uv = float2((mid.x - 0.5) * fill + 0.5, mid.y);
  }
  float3 pixColor= pictureAt(uv);
  pout.fragColor= float4(toned(pixColor, pin.pass_uv, cell), 1.0);
  return pout;
}
