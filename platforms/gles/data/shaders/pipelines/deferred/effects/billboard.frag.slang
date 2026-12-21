#include "pipelines/deferred/lib/billboard_varyings.slang"

struct Targets
{
  float4 fragDiffColor : SV_Target0;
  float4 fragPosition : SV_Target1;
  float4 fragNormal : SV_Target2;
  float4 fragEmission : SV_Target3;
};

uniform Sampler2D uAlbedo;
uniform int hasAlbedo;
// alpha below this is cut out (0.5 in the sun's shadow bake: binary)
uniform float uAlphaCut;

// a tree's picture lit as the round crown it shows, the way the 3D trees near
// the camera are (racing/track_rail.frag and models/tree/source/make_models.py):
// the normal out of the crown's middle and a little up, the shade asked for
// from outside it. Shape 1: an egg round its middle; 2: a cone, as a spruce
void crownLight(BillboardVaryings pin, inout Targets pout)
{
  const float3 up = float3(0.0, 0.0, 1.0);
  float3 right = normalize(cross(pin.pass_face, up));
  float x = pin.pass_uv.x * 2.0 - 1.0;
  float y = pin.pass_uv.y * 2.0 - 1.0;
  float halfW = pin.pass_crown.z;
  float3 o;
  float deep;
  if (pin.pass_crown.x > 1.5) {
    float r = max(0.5 - 0.5 * y, 0.06);
    deep = halfW * sqrt(max(r * r - x * x, 0.0));
    o = right * (x * halfW) + pin.pass_face * deep;
    o += up * (0.5 * length(o) + 0.02);
  } else {
    float c = pin.pass_crown.y;
    float yy = (y - c) / max(1.0 - c, 0.1);
    float in2 = 1.0 - x * x - yy * yy;
    if (yy < -0.95 && abs(x) < 0.15) { // (the trunk under it)
      pout.fragNormal = float4(normalize(pin.pass_face + right * (x * 5.0)), 1.0);
      return;
    }
    deep = halfW * sqrt(max(in2, 0.0));
    o = right * (x * halfW) + up * ((y - c) * pin.pass_crown.w) + pin.pass_face * deep;
  }
  float3 n = normalize(normalize(o) * 0.8 + up * 0.45);
  pout.fragNormal = float4(n, 1.0);
  pout.fragPosition = float4(pin.pass_wpos + pin.pass_face * deep * 0.85 + n * 0.9, 0.0);
}

[shader("fragment")]
Targets main(BillboardVaryings pin)
{
  Targets pout = {};
  float4 col = float4(1.0, 1.0, 1.0, 1.0);
  if (hasAlbedo != 0) {
    if (pin.pass_is_font != 0) {
      float a = uAlbedo.Sample(pin.pass_uv).r;
      if (a < 0.01) {
        discard;
      }
      col = float4(pin.pass_tint.rgb * a, a * pin.pass_tint.a);
    } else {
      col = uAlbedo.Sample(pin.pass_uv);
      if (col.a < max(uAlphaCut, 0.01)) {
        discard;
      }
    }
  } else {
    float2 c = pin.pass_uv * 2.0 - 1.0;
    if (dot(c, c) > 1.0) {
      discard;
    }
  }

  pout.fragDiffColor = float4(col.rgb, 1.0);
  pout.fragPosition = float4(pin.pass_wpos, 1.0);
  pout.fragNormal = float4(0.0, 0.0, 1.0, 1.0);
  if (pin.pass_is_font != 0) {
    pout.fragEmission = float4(pin.pass_tint.rgb * 0.2, 1.0);
  } else {
    pout.fragEmission = float4(float3(0.2), 1.0);
  }
  if (pin.pass_crown.x > 0.5) {
    crownLight(pin, pout);
  }
  return pout;
}
