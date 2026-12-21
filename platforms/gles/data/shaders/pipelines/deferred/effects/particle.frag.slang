#include "pipelines/deferred/lib/particle_varyings.slang"

struct Targets
{
  float4 fragDiffColor : SV_Target0;
  float4 fragPosition : SV_Target1;
  float4 fragNormal : SV_Target2;
  float4 fragEmission : SV_Target3;
};

// one texture per slot; each particle has its own (particle_pool.h)
uniform Sampler2D uAlbedo1;
uniform Sampler2D uAlbedo2;
uniform Sampler2D uAlbedo3;
uniform Sampler2D uAlbedo4;
uniform Sampler2D uAlbedo5;
uniform Sampler2D uAlbedo6;
uniform Sampler2D uAlbedo7;
uniform Sampler2D uAlbedo8;

float4 albedoOf(int slot, float2 uv)
{
  if (slot == 1) return uAlbedo1.Sample(uv);
  if (slot == 2) return uAlbedo2.Sample(uv);
  if (slot == 3) return uAlbedo3.Sample(uv);
  if (slot == 4) return uAlbedo4.Sample(uv);
  if (slot == 5) return uAlbedo5.Sample(uv);
  if (slot == 6) return uAlbedo6.Sample(uv);
  if (slot == 7) return uAlbedo7.Sample(uv);
  return uAlbedo8.Sample(uv);
}

[shader("fragment")]
Targets main(ParticleVaryings pin)
{
  Targets pout = {};
  if (pin.pass_life <= 0.0) {
    discard;
  }

  float4 col = float4(1.0, 1.0, 0.0, 1.0);
  if (pin.pass_tex > 0) {
    col = albedoOf(pin.pass_tex, pin.pass_uv);
  } else {
    float2 c = pin.pass_uv * 2.0 - 1.0;
    if (dot(c, c) > 1.0) {
      discard;
    }
  }

  // fade: the texture's alpha, thick when emitted and thinning exponentially
  // with age over the 1.1 s of a dust puff's life (pass_life counts the
  // seconds left), so the trail stays short. The G-buffer has no blending,
  // so the fade is screen-door dithered: drop a pattern of pixels as alpha
  // falls.
  float age = max(1.1 - pin.pass_life, 0.0);
  float alpha = col.a * 0.9 * exp(-3.5 * age);
  float dither = frac(52.9829189 * frac(dot(pin.clip.xy, float2(0.06711056, 0.00583715))));
  if (alpha <= dither) {
    discard;
  }

  pout.fragDiffColor = col;
  // w < 0.5 marks a pixel the ambient occlusion leaves alone (ssao.frag):
  // particles neither get it nor cast it on what is behind them
  pout.fragPosition = float4(pin.pass_wpos, 0.25);
  pout.fragNormal = float4(0.0, 0.0, 1.0, 1.0);
  pout.fragEmission = float4(0.5, 0.5, 0.5, 1.0);
  return pout;
}
