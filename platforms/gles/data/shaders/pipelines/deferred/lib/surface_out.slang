#pragma once
#include "common/lib/mesh_varyings.slang"
#include "pipelines/deferred/lib/surface_targets.slang"

// a plain surface of a colour
SurfaceTargets surface_out(MeshVaryings pin, float3 colour)
{
  SurfaceTargets pout = {};
#ifdef MATERIAL_PREVIEW_PASS
  pout.fragPreviewColor = float4(colour, 1.0);
#else
  pout.fragDiffColor = float4(colour, 1.0);
  pout.fragPosition = float4(pin.pass_world_pos, 1.0);
  pout.fragNormal = float4(pin.pass_world_normal, 1.0);
  pout.fragEmission = float4(float3(0.2), 1.0);
#endif
  return pout;
}
