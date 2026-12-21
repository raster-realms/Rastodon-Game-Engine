// variant: MATERIAL_PREVIEW_PASS
#define MAX_NUM_LIGHTS 4

//pass
#include "common/lib/mesh_varyings.slang"
#include "pipelines/deferred/lib/surface_targets.slang"

//UNIFORMS

//samplers
uniform Sampler2D texture0;
uniform Sampler2DArray texture_sampler;

uniform float3 campos;
uniform float t;
uniform float dt;

[shader("fragment")]
SurfaceTargets main(MeshVaryings pin)
{
  SurfaceTargets pout = {};

  float3 outp_col= float3(1.0, 1.0, 1.0);

#ifdef MATERIAL_PREVIEW_PASS
  float4 colss = texture0.Sample(pin.pass_tex_coord);
  pout.fragPreviewColor = float4(colss.xyz, 1.0);
#else
  float4 colss= texture_sampler.Sample(float3(pin.pass_tex_coord, 1.0));
  outp_col= colss.xyz;

  pout.fragDiffColor= float4(outp_col.xyz, 1.0);
  pout.fragPosition= float4(pin.pass_world_pos, 1.0);
  pout.fragNormal= float4(pin.pass_world_normal, 1.0);
  pout.fragEmission= float4(0.0, 0.0, 0.0, 1.0);
#endif
  return pout;
}
