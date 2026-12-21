// variant: MATERIAL_PREVIEW_PASS
#define MAX_NUM_LIGHTS 4

//pass
#include "common/lib/mesh_varyings.slang"
#include "pipelines/deferred/lib/surface_targets.slang"

//UNIFORMS

//samplers
uniform Sampler2D texture0;

uniform float3 campos;
uniform float t;
uniform float dt;

uniform float num_lights;
uniform float3 lightpos[MAX_NUM_LIGHTS];
uniform Sampler2D lightshadowmap[MAX_NUM_LIGHTS];

uniform float3 offset0;
uniform float3 scale0;

float linearize_depth(float depth, float znear, float zfar)
{
    return (-zfar * znear / (depth * (zfar - znear) - zfar)) / zfar;
}

#include "common/lib/random.slang"
#include "common/lib/color_space.slang"

[shader("fragment")]
SurfaceTargets main(MeshVaryings pin)
{
  SurfaceTargets pout = {};

  float3 outp_col= float3(1.0, 1.0, 1.0);
  float outp_opac= 1.0;
  float2 scaledCoord= pin.pass_tex_coord;
  //scaledCoord.x+=0.175;
  //scaledCoord.y+=0.425;

  float2 matScaleFactor= scale0.xy;
  float2 matOffsetFactor= float2(0.5, 0.5)- matScaleFactor*0.5+ float2(offset0.x, 1.0-offset0.y);
  scaledCoord*=matScaleFactor;//+matOffsetFactor;
  scaledCoord+=matOffsetFactor;

  float4 colss= texture0.Sample(scaledCoord);
  outp_col= colss.xyz;

#ifdef MATERIAL_PREVIEW_PASS
  pout.fragPreviewColor = float4(outp_col, 1.0);
#else
  float4 surfaceColor= float4(outp_col.xyz, 1.0);
  pout.fragDiffColor= float4(surfaceColor.xyz, 1.0);
  pout.fragPosition= float4(pin.pass_world_pos, 1.0);
  pout.fragNormal= float4(pin.pass_world_normal, 1.0);
  pout.fragEmission= float4(float3(0.2), 1.0);
#endif
  return pout;
}
