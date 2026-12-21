#include "common/lib/glsl.slang"

#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

uniform Sampler2D screen_color;
uniform float t;
uniform float dt;

static const float FXAA_EDGE_THRESHOLD     = 0.125;
static const float FXAA_EDGE_THRESHOLD_MIN = 0.0625;
static const float FXAA_SPAN_MAX           = 8.0;
static const float FXAA_REDUCE_MUL         = 1.0 / 8.0;
static const float FXAA_REDUCE_MIN         = 1.0 / 128.0;

static const float3 LUMA_W = float3(0.299, 0.587, 0.114);

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  float2 invVP = 1.0 / float2(texture_size(screen_color));
  float2 uv    = pin.pass_uv;

  float3 rgbM  = screen_color.Sample(uv).rgb;
  float3 rgbNW = screen_color.Sample(uv + float2(-1.0, -1.0) * invVP).rgb;
  float3 rgbNE = screen_color.Sample(uv + float2( 1.0, -1.0) * invVP).rgb;
  float3 rgbSW = screen_color.Sample(uv + float2(-1.0,  1.0) * invVP).rgb;
  float3 rgbSE = screen_color.Sample(uv + float2( 1.0,  1.0) * invVP).rgb;

  float lumaM  = dot(rgbM,  LUMA_W);
  float lumaNW = dot(rgbNW, LUMA_W);
  float lumaNE = dot(rgbNE, LUMA_W);
  float lumaSW = dot(rgbSW, LUMA_W);
  float lumaSE = dot(rgbSE, LUMA_W);

  float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
  float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
  float lumaRange = lumaMax - lumaMin;

  if (lumaRange < max(FXAA_EDGE_THRESHOLD_MIN, lumaMax * FXAA_EDGE_THRESHOLD)) {
    pout.fragColor = float4(rgbM, 1.0);
    return pout;
  }

  float2 dir;
  dir.x = -((lumaNW + lumaNE) - (lumaSW + lumaSE));
  dir.y =  ((lumaNW + lumaSW) - (lumaNE + lumaSE));

  float dirReduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * 0.25 * FXAA_REDUCE_MUL,
                        FXAA_REDUCE_MIN);
  float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);

  dir = clamp(dir * rcpDirMin,
              float2(-FXAA_SPAN_MAX),
              float2( FXAA_SPAN_MAX)) * invVP;

  float3 rgbA = 0.5 * (
    screen_color.Sample(uv + dir * (1.0 / 3.0 - 0.5)).rgb +
    screen_color.Sample(uv + dir * (2.0 / 3.0 - 0.5)).rgb);

  float3 rgbB = rgbA * 0.5 + 0.25 * (
    screen_color.Sample(uv + dir * -0.5).rgb +
    screen_color.Sample(uv + dir *  0.5).rgb);

  float lumaB = dot(rgbB, LUMA_W);
  float3 outRGB = (lumaB < lumaMin || lumaB > lumaMax) ? rgbA : rgbB;
  pout.fragColor = float4(outRGB, 1.0);
  return pout;
}
