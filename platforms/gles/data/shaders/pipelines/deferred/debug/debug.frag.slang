//pass
#include "pipelines/deferred/lib/debug_varyings.slang"
#include "pipelines/deferred/lib/surface_targets.slang"

#include "pipelines/deferred/lib/debug_overlay.slang"

uniform float3 line_color;

uniform float3 campos;
uniform float t;
uniform float dt;

[shader("fragment")]
SurfaceTargets main(DebugVaryings pin)
{
  SurfaceTargets pout = {};

  float3 wireCol= line_color;
  pout.fragDiffColor= float4(0.0, 0.0, 0.0, 1.0);
  pout.fragPosition= float4(pin.pass_world_pos, 1.0);
  pout.fragNormal= float4(0.0, 0.0, 1.0, 1.0);
  pout.fragEmission= float4(0.0, 0.0, 0.0, 1.0);

#ifdef ENV_MODE_DEBUG
  float dbgAlpha= 0.65;
  pout.fragDebugColor= float4(wireCol, dbgAlpha);
#endif
  return pout;
}
