#pragma once
// What a material draws to; what it leaves out is 0.
struct SurfaceTargets
{
#ifdef MATERIAL_PREVIEW_PASS
  float4 fragPreviewColor : SV_Target0;
#else
  float4 fragDiffColor : SV_Target0;
  float4 fragPosition : SV_Target1;
  float4 fragNormal : SV_Target2;
  float4 fragEmission : SV_Target3;
#ifdef ENV_MODE_DEBUG
  float4 fragDebugColor : SV_Target4; // the lines of the editors, see debug_overlay
#endif
#endif
};
