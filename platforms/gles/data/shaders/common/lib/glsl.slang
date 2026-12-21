#pragma once
// What GLSL has and Slang doesn't (or has otherwise).

// the sign of y, not of x as fmod
float glmod(float x, float y) { return x - y * floor(x / y); }
float2 glmod(float2 x, float y) { return x - y * floor(x / y); }
float3 glmod(float3 x, float y) { return x - y * floor(x / y); }

// (GetDimensions makes GLSL newer than the 3.3 and ES 3.0 we have)
int2 texture_size(Sampler2D tex)
{
  __target_switch {
  case glsl:
    __intrinsic_asm "textureSize($0, 0)";
  default:
    uint w, h;
    tex.GetDimensions(w, h);
    return int2(w, h);
  }
}
