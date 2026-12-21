#include "pipelines/deferred/lib/billboard_varyings.slang"

struct VertexIn
{
  [[vk::location(0)]] float3 pos : POS;
  uint instance : SV_InstanceID;
};

uniform float4x4 projectionMatrix;
uniform float4x4 viewMatrix;
uniform float4x4 camface_trans;
uniform float3 camPos;
uniform Sampler2D uState;
uniform Sampler2D uExtra;
uniform Sampler2D uGlyph;
uniform Sampler2D uColor;
uniform Sampler2D uLocal;
uniform int texWidth;
uniform int uFilterTexIndex;
// the draw list: this texture's visible slots start at uIndexBase
uniform Sampler2D uIndex;
uniform int uIndexBase;

[shader("vertex")]
BillboardVaryings main(VertexIn vin)
{
  BillboardVaryings vout = {};
  int w = max(texWidth, 1);
  int li = uIndexBase + int(vin.instance);
  int id = int(uIndex.Load(int3(int2(li % w, li / w), 0)).x + 0.5);
  int2 coord = int2(id % w, id / w);
  float4 st = uState.Load(int3(coord, 0));
  float4 ex = uExtra.Load(int3(coord, 0));
  if (st.w <= 0.0 || int(ex.z + 0.5) != uFilterTexIndex) {
    vout.pass_wpos = float3(0.0);
    vout.pass_uv = float2(0.0);
    vout.pass_tint = float4(1.0);
    vout.pass_is_font = 0;
    vout.pass_crown = float4(0.0);
    vout.pass_face = float3(0.0, 1.0, 0.0);
    vout.clip = float4(2.0, 2.0, 2.0, 1.0);
    return vout;
  }

  float halfSizeX = max(ex.x, 0.001);
  float halfSizeY = max(ex.w, 0.001);
  int mode = int(ex.y + 0.5);
  int basisMode = mode >= 2 ? (mode - 2) : mode;
  vout.pass_is_font = mode >= 2 ? 1 : 0;
  vout.pass_tint = uColor.Load(int3(coord, 0));
  vout.pass_crown = float4(0.0);
  vout.pass_face = float3(0.0, 1.0, 0.0);

  float2 lp = float2(vin.pos.x * halfSizeX, vin.pos.y * halfSizeY);
  float3 anchor = st.xyz;

  if (vout.pass_is_font != 0) {
    float2 planeOff = uLocal.Load(int3(coord, 0)).xy;
    if (basisMode == 0) {
      float3 glyphCenter = anchor + (mul(float4(planeOff.x, planeOff.y, 0.0, 0.0), camface_trans)).xyz;
      float3 cornerOff = (mul(float4(lp.x, lp.y, 0.0, 0.0), camface_trans)).xyz;
      vout.pass_wpos = glyphCenter + cornerOff;
    } else {
      float3 lockAxis = float3(0.0, 0.0, 1.0);
      float3 toCam = camPos - anchor;
      float3 faceDir = toCam - lockAxis * dot(toCam, lockAxis);
      if (dot(faceDir, faceDir) < 1e-8) {
        faceDir = float3(0.0, 1.0, 0.0);
      }
      faceDir = normalize(faceDir);
      float3 right = normalize(cross(faceDir, lockAxis));
      float3 glyphCenter = anchor + right * planeOff.x + lockAxis * planeOff.y;
      vout.pass_wpos = glyphCenter + right * lp.x + lockAxis * lp.y;
    }
  } else if (basisMode == 0) {
    float3 offset = (mul(float4(lp.x, lp.y, 0.0, 0.0), camface_trans)).xyz;
    vout.pass_wpos = anchor + offset;
  } else {
    float3 lockAxis = float3(0.0, 0.0, 1.0);
    float3 toCam = camPos - anchor;
    float3 faceDir = toCam - lockAxis * dot(toCam, lockAxis);
    if (dot(faceDir, faceDir) < 1e-8) {
      faceDir = float3(0.0, 1.0, 0.0);
    }
    faceDir = normalize(faceDir);
    float3 right = normalize(cross(faceDir, lockAxis));
    vout.pass_wpos = anchor + right * lp.x + lockAxis * lp.y;
    vout.pass_crown = float4(uLocal.Load(int3(coord, 0)).zw, halfSizeX, halfSizeY);
    vout.pass_face = faceDir;
  }

  float u = vin.pos.x * 0.5 + 0.5;
  float v = vin.pos.y * 0.5 + 0.5;
  if (vout.pass_is_font != 0) {
    float4 glyph = uGlyph.Load(int3(coord, 0));
    vout.pass_uv = float2(lerp(glyph.x, glyph.z, u), lerp(glyph.w, glyph.y, v));
  } else {
    vout.pass_uv = float2(u, v);
  }
  vout.clip = mul(mul(float4(vout.pass_wpos, 1.0), viewMatrix), projectionMatrix);
  return vout;
}
