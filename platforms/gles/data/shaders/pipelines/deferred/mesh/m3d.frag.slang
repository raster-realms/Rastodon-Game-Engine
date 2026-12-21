// variant: MATERIAL_PREVIEW_PASS
// The material of an m3d model, all the engine can show of it:
//   Kd, map_Kd   its colour; a picture replaces the colour, as in Blender
//   d, map_D     see-through: left out points, and cut where it is under a half
//   Ke, map_Ke   its own light
//   map_N, map_Km  normal map, or a picture of the height; Km how strong
//   Pr, Pm, map_Pr, map_Pm  smooth and metal ones mirror what is round them
// What a material does not have is filled in by complete_m3d_material().
#include "common/lib/glsl.slang"

#include "common/lib/mesh_varyings.slang"
#include "pipelines/deferred/lib/surface_targets.slang"

#ifdef MATERIAL_PREVIEW_PASS
#else
#endif

uniform Sampler2D texture0; // map_Kd, white without one
uniform Sampler2D map_D;
uniform Sampler2D map_Ke;
uniform Sampler2D map_N;
uniform Sampler2D map_Km;
uniform Sampler2D map_Pr;
uniform Sampler2D map_Pm;
// which of them there are: x D, y Ke, z N, w Km; x Pr, y Pm
uniform float4 m3d_maps;
uniform float4 m3d_maps_pbr;

uniform float3 offset0;
uniform float3 scale0;
uniform float4 Kd;
uniform float4 Ke;
uniform float Km;
uniform float d;
uniform float Pr;
uniform float Pm;

bool isGrey(float3 c) // (pictures with one channel are red)
{
  return (c.g == 0.0 && c.b == 0.0) || (abs(c.r - c.g) < 0.03 && abs(c.g - c.b) < 0.03);
}

// the normal a picture gives, x to its right and y up: a normal map, or the
// slope of any other picture, taken as the height (some models have the colour
// picture there)
float3 pictureNormal(Sampler2D tex, float2 uv)
{
  // (a normal map is light blue as a whole)
  float3 whole = tex.SampleLevel(uv, 20.0).rgb;
  if (whole.b > 0.6 && whole.b > whole.r + 0.15 && whole.b > whole.g + 0.15) {
    return tex.Sample(uv).rgb * 2.0 - 1.0;
  }
  float3 grey = isGrey(whole) ? float3(1.0, 0.0, 0.0) : float3(0.3, 0.6, 0.1);
  float2 px = 1.0 / float2(texture_size(tex));
  float x = dot(tex.Sample(uv + float2(px.x, 0.0)).rgb - tex.Sample(uv - float2(px.x, 0.0)).rgb, grey);
  float y = dot(tex.Sample(uv - float2(0.0, px.y)).rgb - tex.Sample(uv + float2(0.0, px.y)).rgb, grey);
  return float3(-x * 2.0, -y * 2.0, 1.0);
}

// n along the picture to the world's, by how the picture lies on the surface
// here (no tangents needed, mirrored pictures are right too)
float3 toWorld(MeshVaryings pin, float3 n, float3 N, float2 uv)
{
  float3 px = ddx(pin.pass_world_pos);
  float3 py = ddy(pin.pass_world_pos);
  float2 ux = ddx(uv);
  float2 uy = ddy(uv);
  // (a picture pulled to a line or a point there has no direction)
  if (abs(ux.x * uy.y - ux.y * uy.x) <= 0.01 * length(ux) * length(uy)) {
    return N;
  }
  float3 a = cross(py, N);
  float3 b = cross(N, px);
  float3 T = a * ux.x + b * uy.x;
  float3 B = a * ux.y + b * uy.y;
  float len2 = max(dot(T, T), dot(B, B));
  if (len2 <= 0.0) {
    return N;
  }
  return normalize((T * n.x + B * n.y) * rsqrt(len2) + N * n.z);
}

// 0 .. 1, another for each of 4 x 4 points
float pointOrder(MeshVaryings pin)
{
  int2 p = int2(pin.clip.xy) & 3;
  int v = (p.x ^ p.y) & 1;
  int w = ((p.x ^ p.y) >> 1) & 1;
  return (float(v * 8 + (p.y & 1) * 4 + w * 2 + ((p.y >> 1) & 1)) + 0.5) / 16.0;
}

[shader("fragment")]
SurfaceTargets main(MeshVaryings pin)
{
  SurfaceTargets pout = {};

  // m3d counts a picture's v from its bottom, the engine's textures from the top
  float2 st = pin.pass_tex_coord * scale0.xy + float2(0.5) - scale0.xy * 0.5 + offset0.xy;
  float2 uv = float2(st.x, 1.0 - st.y);

  float4 tex = texture0.Sample(uv);
  bool picture = texture_size(texture0).x > 1;
  float3 outp_col = picture ? tex.rgb : tex.rgb * Kd.rgb;

  // (the colour's own alpha says nothing here: it is often something else)
  float cut = 1.0;
  if (m3d_maps.x > 0.5) {
    float4 a = map_D.Sample(uv);
    cut = a.a < 1.0 || !isGrey(a.rgb) ? a.a : a.r;
  }
  if (cut < 0.5 || d <= pointOrder(pin)) {
    discard;
  }

  float3 glow = Ke.rgb;
  if (m3d_maps.y > 0.5) {
    glow = map_Ke.Sample(uv).rgb;
  }

  float3 N = normalize(pin.pass_world_normal);
  if (m3d_maps.z > 0.5 || m3d_maps.w > 0.5) {
    float3 n = m3d_maps.z > 0.5 ? pictureNormal(map_N, uv) : pictureNormal(map_Km, uv);
    N = toWorld(pin, float3(n.xy * Km, max(n.z, 0.05)), N, st);
  }

  float rough = m3d_maps_pbr.x > 0.5 ? map_Pr.Sample(uv).r : Pr;
  float metal = m3d_maps_pbr.y > 0.5 ? map_Pm.Sample(uv).r : Pm;
  float gloss = (1.0 - rough) * (1.0 - rough) * lerp(0.25, 1.0, metal);

#ifdef MATERIAL_PREVIEW_PASS
  pout.fragPreviewColor = float4(outp_col + glow, 1.0);
#else
  // (the light is multiplied by the colour later, its own light must not be)
  pout.fragDiffColor = float4(max(outp_col, glow * 0.05), 1.0);
  pout.fragPosition = float4(pin.pass_world_pos, 1.0);
  // (w 3 and up: shiny, for the compose pass)
  pout.fragNormal = float4(N, gloss > 0.1 ? 3.0 + clamp(gloss, 0.0, 1.0) : 1.0);
  pout.fragEmission = float4(float3(0.2) + glow / max(pout.fragDiffColor.rgb, float3(0.05)), 1.0);
#endif
  return pout;
}
