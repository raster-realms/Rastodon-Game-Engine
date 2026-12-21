#include "pipelines/deferred/lib/trail_varyings.slang"

struct Targets
{
  float4 fragDiffColor : SV_Target0;
  float4 fragPosition : SV_Target1;
  float4 fragNormal : SV_Target2;
  float4 fragEmission : SV_Target3;
};

uniform float3 line_color;
uniform float t_end;
uniform float t_alpha;

[shader("fragment")]
Targets main(TrailVaryings pin)
{
  Targets pout = {};
  float4 diffuseColour = float4(line_color, 1.0);
  diffuseColour.a = clamp(
    3.0 * min(
      max((t_alpha + 0.3) - (1.0 - pin.pass_advancec), 0.0),
      max(t_end - pin.pass_advancec, 0.0)),
    0.0,
    1.0);

  pout.fragDiffColor = diffuseColour;
  pout.fragPosition = float4(pin.pass_wpos, 1.0);
  pout.fragNormal = float4(0.0, 0.0, 1.0, 1.0);
  pout.fragEmission = float4(0.5, 0.5, 0.5, 1.0);
  return pout;
}
