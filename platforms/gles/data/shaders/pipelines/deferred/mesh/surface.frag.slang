// variant: SURFACE_MODEL_M3D
// variant: MATERIAL_PREVIEW_PASS
#ifdef SURFACE_MODEL_M3D
#include "pipelines/deferred/lib/surface_m3d.slang"
#else
#include "pipelines/deferred/lib/surface_generic.slang"
#endif

#include "common/lib/mesh_varyings.slang"
#include "pipelines/deferred/lib/surface_out.slang"

#ifdef MATERIAL_PREVIEW_PASS
#else
#endif

uniform float3 campos;
uniform float t;
uniform float dt;

[shader("fragment")]
SurfaceTargets main(MeshVaryings pin)
{
  SurfaceTargets pout = {};

  float3 outp_col = surface_sample_albedo(pin.pass_tex_coord);

  pout = surface_out(pin, outp_col);
  return pout;
}
