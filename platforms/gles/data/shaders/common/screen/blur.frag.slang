#include "common/lib/glsl.slang"

#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

uniform Sampler2D tex;
uniform int axis;

static const float BLOOM_RADIUS = 5.0;

float3 extractBright(float3 c)
{
  float lum = max(max(c.r, c.g), c.b);
  const float threshold = 0.32;
  const float knee = 0.32;
  float soft = lum - threshold + knee;
  soft = clamp(soft, 0.0, 2.0 * knee);
  soft = (soft * soft) / max(4.0 * knee, 1e-5);
  return c * soft;
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  float2 texelSize = 1.0 / float2(texture_size(tex));
  const float r = BLOOM_RADIUS;
  const int ri = int(ceil(r));

  float3 col = float3(0.0);
  float wSum = 0.0;

  for(int i = -ri; i <= ri; ++i) {
    float x = float(i);
    float w = exp(-(x * x) / (2.0 * r * r));
    float2 offset = (axis == 0)
                  ? float2(x * texelSize.x, 0.0)
                  : float2(0.0, x * texelSize.y);
    float3 s = tex.Sample(pin.pass_uv + offset).xyz;
    if(axis == 0) {
      s = extractBright(s);
    }
    col += s * w;
    wSum += w;
  }

  pout.fragColor = float4(col / max(wSum, 1e-5), 1.0);
  return pout;
}
