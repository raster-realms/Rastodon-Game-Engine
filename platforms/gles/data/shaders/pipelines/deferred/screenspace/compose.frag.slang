#include "common/lib/glsl.slang"

#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

uniform Sampler2D screen_albedo;
uniform Sampler2D screen_emission;
#ifdef ENV_MODE_DEBUG
uniform Sampler2D screen_debug;
#endif
uniform Sampler2D screen_depth;

uniform Sampler2D screen_bloom;
uniform Sampler2D screen_position;

uniform float t;
uniform float dt;

uniform int bloom;
uniform float bloom_intensity;
uniform float exposure;
uniform float gamma;

uniform float4x4 invViewProj;
uniform int sky_enabled;
uniform Sampler2D sky_equirect;
// the procedural sky (settings: rendering.sky_*), and the water's
// reflections: the normal buffer (w 2: water, 3 to 4: a car's paint, by how
// shiny, -1: its colour shown as it is, whatever the light), the view's projection, the
// camera
uniform int sky_procedural;
uniform float3 sky_zenith;
uniform float3 sky_horizon;
uniform float3 sky_sun;
uniform float3 sky_sun_dir;
// the clouds: 0 none, 1 the picture of the whole sky, 2 and the view's own
uniform int sky_cloud_mode;
uniform Sampler2D sky_cloud_map;
uniform Sampler2D sky_cloud_view;
uniform Sampler2D screen_normal;
uniform float4x4 viewProj;
uniform float3 camPos;
// the map's water plane (rendering.water_*): x level, y clarity (m)
uniform int water_plane;
uniform float4 water_info;
uniform float3 water_colour;

#include "common/lib/transform.slang"
#include "common/lib/color_space.slang"

#include "common/lib/random.slang"
#include "common/lib/sky_map.slang"
#include "pipelines/deferred/lib/debug_overlay.slang"

float unpackDepth(const in float4 rgba)
{
	return rgba.r;
}

float read_depth(Sampler2D tex, const in float2 coord, float near, float far)
{
	float depth = unpackDepth(tex.Sample(coord));
	return (2.0 * near) / ((near + far) - (depth * (far - near)));
}

#ifdef ENV_MODE_DEBUG
float4 fetch_debug(int2 pix)
{
  return screen_debug.Load(int3(pix, 0));
}

float fetch_depth_raw(int2 pix)
{
  return screen_depth.Load(int3(pix, 0)).r;
}

float linearize_depth(float depth, float near, float far)
{
  return (2.0 * near) / ((near + far) - (depth * (far - near)));
}

int2 debug_pix(float2 uv, int2 sz)
{
  return clamp(int2(floor(uv * float2(sz))), int2(0), sz - 1);
}

bool editor_sel_marker(float2 uv)
{
  int2 sz= texture_size(screen_debug);
  return fetch_debug(debug_pix(uv, sz)).a >= 0.99;
}

float editor_sel_outline(float2 uv,
                         float centerDepthRaw,
                         float near,
                         float far,
                         out float3 contourCol)
{
  contourCol= float3(0.0);
  int2 sz= texture_size(screen_debug);
  int2 pix= debug_pix(uv, sz);
  float4 centerDbg= fetch_debug(pix);
  if (centerDbg.a < 0.99) {
    return 0.0;
  }

  contourCol= centerDbg.rgb;
  const float depthBias= 0.0002;
  const float overlayFarBias= 0.002;
  bool hasOuterEdge= false;
  bool occludedFromFront= false;

  for (int j= -2; j <= 2; j++) {
    for (int i= -2; i <= 2; i++) {
      if (i == 0 && j == 0) {
        continue;
      }
      int2 npix= clamp(pix + int2(i, j), int2(0), sz - 1);
      float4 nDbg= fetch_debug(npix);
      if (nDbg.a >= 0.99) {
        continue;
      }

      float nDepthRaw= fetch_depth_raw(npix);
      bool nSky= linearize_depth(nDepthRaw, near, far) > 0.9999;
      if (debug_is_contour_overlay(nDbg)) {
        if (nSky || nDepthRaw > centerDepthRaw + overlayFarBias) {
          hasOuterEdge= true;
        }
        continue;
      }

      if (nDepthRaw < centerDepthRaw - depthBias) {
        occludedFromFront= true;
        continue;
      }

      if (nSky || nDepthRaw >= centerDepthRaw - depthBias) {
        hasOuterEdge= true;
      }
    }
  }
  return (hasOuterEdge && !occludedFromFront) ? 1.0 : 0.0;
}
#endif

// --- the sky ----------------------------------------------------------------

// the panorama in direction dir (engine Z up: u = azimuth round Z, v = 0 at
// the zenith)
float3 skyPanorama(float3 dir)
{
  float u = atan2(dir.y, dir.x) * 0.15915494 + 0.5;
  float v = acos(clamp(dir.z, -1.0, 1.0)) * 0.31830989;
  return sky_equirect.SampleLevel(float2(u, v), 0.0).rgb;
}

// the clouds in direction dir, from the pass before (passes/sky.cpp): what they
// add (rgb) and how much of the sky behind them shows (a). `here`: for this
// pixel of the view itself, where they may have their own finer picture.
float4 skyCloudsAlong(ScreenVaryings pin, float3 dir, bool here)
{
  if (sky_cloud_mode == 0) {
    return float4(0.0, 0.0, 0.0, 1.0);
  }
  if (here && sky_cloud_mode == 2) {
    return sky_cloud_view.SampleLevel(pin.pass_uv, 0.0);
  }
  float4 c = sky_cloud_map.SampleLevel(skyMapUv(dir, float(texture_size(sky_cloud_map).y)), 0.0);
  float over = smoothstep(-0.02, 0.0, dir.z); // (none under the horizon)
  return float4(c.rgb * over, lerp(1.0, c.a, over));
}

// the procedural sky in direction dir, as displayed: one gradient from the
// horizon up to the zenith, brighter round the sun; the clouds over
// it (skyCloudsAlong); the sun's disk where they let it through
float3 skyProcedural(ScreenVaryings pin, float3 dir, bool withSun, bool here)
{
  float3 sunDir = normalize(sky_sun_dir);
  float up = clamp(dir.z, -1.0, 1.0);
  float h = pow(max(up, 0.0), 0.5);
  float3 col = lerp(sky_horizon, sky_zenith, h);
  if (up < 0.0) {
    col = sky_horizon * (1.0 - 0.3 * min(-up * 4.0, 1.0)); // (under the horizon)
  }
  float cs = max(dot(dir, sunDir), 0.0);
  col += sky_sun * (0.3 * pow(cs, 6.0) + 0.3 * pow(cs, 60.0)) * (1.0 - 0.6 * h);
  if (withSun) {
    float disk = smoothstep(0.99965, 0.99982, cs);
    col = lerp(col, sky_sun * 1.5 + float3(0.2), disk);
  }
  float4 clouds = skyCloudsAlong(pin, dir, here);
  col = col * clouds.a + clouds.rgb;
  return clamp(col, 0.0, 1.0);
}

float3 skyIn(ScreenVaryings pin, float3 dir, bool withSun, bool here)
{
  if (sky_procedural == 1) {
    return skyProcedural(pin, dir, withSun, here);
  }
  return sky_enabled == 1 ? skyPanorama(dir) : float3(0.37, 0.40, 0.37);
}

// --- water: the sky and the scene mirrored in it ------------------------------

float3 toneMap(float3 hdr)
{
  float3 m = float3(1.0) - exp(-min(hdr, float3(32.0)) * max(exposure, 0.0));
  return pow(max(m, float3(0.0)), float3(1.0 / max(gamma, 0.01)));
}

// the reflection over a water pixel (its colour `base`, as displayed): the
// reflected ray marched on the screen, the scene where it passes behind
// what is drawn, else the sky; Fresnel's share of it, and the sun's glint
float3 waterReflectAt(ScreenVaryings pin, float3 base, float3 P, float3 N);

float3 waterReflect(ScreenVaryings pin, float3 base, float2 uv, float3 N)
{
  return waterReflectAt(pin, base, screen_position.Sample(uv).xyz, N);
}

float3 waterReflectAt(ScreenVaryings pin, float3 base, float3 P, float3 N)
{
  float3 V = normalize(P - camPos);
  float3 R = reflect(V, N);
  R.z = abs(R.z); // (never down into it)
  float3 refl = skyIn(pin, R, true, false);
  float stepLen = 0.2;
  float3 q = P + float3(0.0, 0.0, 0.03);
  float3 last = q;
  for (int i = 0; i < 48; ++i) {
    last = q;
    q += R * stepLen;
    stepLen *= 1.1;
    float4 c = mul(float4(q, 1.0), viewProj);
    if (c.w <= 0.01) {
      break;
    }
    float2 s = c.xy / c.w * 0.5 + 0.5;
    if (s.x < 0.0 || s.y < 0.0 || s.x > 1.0 || s.y > 1.0) {
      break;
    }
    if (abs(screen_normal.Sample(s).w - 2.0) < 0.5 || read_depth(screen_depth, s, 0.1, 1000.0) > 0.9999) {
      continue; // (water, or the sky: nothing to hit there)
    }
    float dq = length(q - camPos);
    float ds = length(screen_position.Sample(s).xyz - camPos);
    if (ds < dq && dq - ds < stepLen * 2.5 + 0.4) {
      // narrow it down between the last step and this one
      float3 a = last;
      float3 b = q;
      for (int k = 0; k < 5; ++k) {
        float3 m = (a + b) * 0.5;
        float4 mc = mul(float4(m, 1.0), viewProj);
        float2 ms = mc.xy / mc.w * 0.5 + 0.5;
        if (length(screen_position.Sample(ms).xyz - camPos) < length(m - camPos)) {
          b = m;
        } else {
          a = m;
        }
      }
      float4 bc = mul(float4(b, 1.0), viewProj);
      s = bc.xy / bc.w * 0.5 + 0.5;
      float3 hit = toneMap(screen_emission.Sample(s).xyz * screen_albedo.Sample(s).xyz);
      // (faded at the screen's edges and far along the ray)
      float2 edge = min(s, float2(1.0) - s);
      float keep = smoothstep(0.0, 0.08, min(edge.x, edge.y)) * (1.0 - float(i) / 48.0);
      refl = lerp(refl, hit, keep);
      break;
    }
  }
  float cosV = clamp(dot(-V, N), 0.0, 1.0);
  float fresnel = 0.02 + 0.98 * pow(1.0 - cosV, 5.0);
  float3 col = lerp(base, refl, lerp(0.18, 1.0, fresnel));
  float glint = pow(max(dot(R, normalize(sky_sun_dir)), 0.0), 700.0);
  return col + sky_sun * glint * 3.0;
}

// --- the cars' paint: what is round them mirrored in it --------------------------

// the reflection over a car's pixel (its colour `base`, as displayed), gloss
// 0..1: the reflected ray marched on the screen as the water's, else the sky
// (or, downward, the ground last seen along it)
float3 carReflect(ScreenVaryings pin, float3 base, float3 P, float3 N, float gloss, float lit)
{
  float3 V = normalize(P - camPos);
  if (dot(V, N) > 0.0) {
    N = normalize(N - V * dot(V, N) * 1.02); // (a smoothed normal past the edge)
  }
  float3 R = reflect(V, N);
  float3 refl = skyIn(pin, R, false, false);
  float3 ground = sky_horizon * 0.3;
  bool found = false;
  float stepLen = 0.12;
  float3 q = P + N * 0.06;
  for (int i = 0; i < 40; ++i) {
    float3 last = q;
    q += R * stepLen;
    float4 c = mul(float4(q, 1.0), viewProj);
    if (c.w <= 0.01) {
      break;
    }
    float2 s = c.xy / c.w * 0.5 + 0.5;
    if (s.x < 0.0 || s.y < 0.0 || s.x > 1.0 || s.y > 1.0) {
      break;
    }
    if (read_depth(screen_depth, s, 0.1, 1000.0) > 0.9999) {
      stepLen *= 1.13;
      continue; // (the sky: nothing to hit there)
    }
    float3 seen = screen_position.Sample(s).xyz;
    float w = screen_normal.Sample(s).w;
    float dq = length(q - camPos);
    float ds = length(seen - camPos);
    if (w < 1.5) {
      ground = toneMap(screen_emission.Sample(s).xyz * screen_albedo.Sample(s).xyz);
    }
    // (its own panel, next to where it left it, is not a hit)
    bool own = w > 2.5 && length(seen - P) < 0.35;
    if (!own && ds < dq && dq - ds < stepLen * 1.6 + 0.2) {
      float3 a = last;
      float3 b = q;
      for (int k = 0; k < 5; ++k) {
        float3 m = (a + b) * 0.5;
        float4 mc = mul(float4(m, 1.0), viewProj);
        float2 ms = mc.xy / mc.w * 0.5 + 0.5;
        if (length(screen_position.Sample(ms).xyz - camPos) < length(m - camPos)) {
          b = m;
        } else {
          a = m;
        }
      }
      float4 bc = mul(float4(b, 1.0), viewProj);
      s = bc.xy / bc.w * 0.5 + 0.5;
      float3 hit = toneMap(screen_emission.Sample(s).xyz * screen_albedo.Sample(s).xyz);
      float2 edge = min(s, float2(1.0) - s);
      float keep = smoothstep(0.0, 0.06, min(edge.x, edge.y)) * (1.0 - float(i) / 40.0 * 0.6);
      refl = lerp(R.z < 0.0 ? ground : refl, hit, keep);
      found = true;
      break;
    }
    stepLen *= 1.13;
  }
  if (!found) {
    refl = lerp(refl, ground, smoothstep(0.03, -0.12, R.z));
  }
  float cosV = clamp(dot(-V, N), 0.0, 1.0);
  float fresnel = lerp(0.05, 0.12, gloss) + 0.8 * pow(1.0 - cosV, 4.0);
  float3 col = lerp(base, refl, clamp(fresnel * gloss * 1.2, 0.0, 0.9));
  float glint = pow(max(dot(R, normalize(sky_sun_dir + float3(0.0, 0.0, 1e-5))), 0.0), 350.0);
  return col + sky_sun * glint * gloss * lit * 1.6;
}

// --- the sun's glare ------------------------------------------------------------

float3 viewRayAt(float2 uv)
{
  float2 ndc = uv * 2.0 - 1.0;
  float4 pNear = mul(float4(ndc, -1.0, 1.0), invViewProj);
  float4 pFar = mul(float4(ndc, 1.0, 1.0), invViewProj);
  return normalize(pFar.xyz / pFar.w - pNear.xyz / pNear.w);
}

// the sun's glare over the picture: a glow round it, as much as shows of it
// (the sky on a ring round its place on the screen, the clouds in front),
// growing over the view as you look into it: a wide veil and a starburst
float3 sunGlare(ScreenVaryings pin, float3 col)
{
  if (sky_procedural != 1 || dot(sky_sun_dir, sky_sun_dir) < 1e-6) {
    return col; // (only with the procedural sky: its sun is the one set)
  }
  float3 sunDir = normalize(sky_sun_dir);
  float4 c = mul(float4(camPos + sunDir * 900.0, 1.0), viewProj);
  if (c.w <= 0.0) {
    return col; // (behind the camera)
  }
  float2 s = c.xy / c.w * 0.5 + 0.5;
  float vis = 0.0;
  for (int k = 0; k < 9; ++k) {
    float2 q = s + (k == 8 ? float2(0.0) : float2(cos(float(k) * 0.785), sin(float(k) * 0.785)) * 0.01);
    if (q.x >= 0.0 && q.y >= 0.0 && q.x <= 1.0 && q.y <= 1.0 && read_depth(screen_depth, q, 0.1, 1000.0) > 0.9999) {
      vis += 1.0 / 9.0;
    }
  }
  if (vis <= 0.0) {
    return col;
  }
  vis *= skyCloudsAlong(pin, sunDir, false).a; // (behind a cloud: dimmed)
  float look = max(dot(viewRayAt(float2(0.5)), sunDir), 0.0);
  float grow = pow(look, 6.0);
  float2 size = float2(texture_size(screen_depth));
  float2 d = (pin.pass_uv - s) * float2(size.x / size.y, 1.0);
  float r = length(d);
  float core = exp(-r * lerp(16.0, 6.0, grow));
  float veil = exp(-r * 2.0) * grow;
  float rays = pow(abs(cos(atan2(d.y, d.x) * 6.0 + 0.3)), 24.0) * exp(-r * 4.0);
  float g = vis * (core * (0.3 + 0.7 * grow) + veil * 0.5 + rays * grow * 0.3);
  return min(col + sky_sun * g, float3(1.0));
}

// --- the map's water plane --------------------------------------------------

// small waves on it: a few sines across each other, their slope
float2 planeWaves(float2 p)
{
  float2 s = float2(0.0);
  const float3 W[4] = {float3(0.8, 0.6, 0.9), float3(-0.5, 0.86, 1.3), float3(0.95, -0.3, 2.1), float3(-0.2, -0.98, 3.4)};
  for (int i = 0; i < 4; ++i) {
    float k = W[i].z;
    s += W[i].xy * (0.02 / k * k * cos(dot(W[i].xy, p) * k + t * sqrt(9.8 * k)));
  }
  return s;
}

// what the screen shows at uv, as displayed (the sky where nothing is)
float3 shownAt(float2 uv)
{
  if (read_depth(screen_depth, uv, 0.1, 1000.0) > 0.9999) {
    return water_colour;
  }
  return toneMap(screen_emission.Sample(uv).xyz * screen_albedo.Sample(uv).xyz);
}

// the water plane over this pixel (looking down at it, crossing it before
// what is drawn): what is under it, tinted and blurred by the way under
// water, and its surface's reflections
float3 waterPlane(ScreenVaryings pin, float3 col, bool sky)
{
  float3 dir = viewRayAt(pin.pass_uv);
  float level = water_info.x;
  if (camPos.z <= level || dir.z > -1e-4) {
    return col;
  }
  float tHit = (level - camPos.z) / dir.z;
  float tScene = sky ? 1e9 : length(screen_position.Sample(pin.pass_uv).xyz - camPos);
  if (tHit >= tScene) {
    return col;
  }
  float3 P = camPos + dir * tHit;
  float under = min(tScene - tHit, 200.0);
  // blurred the deeper the way under water (a ring of taps round it)
  float2 size = float2(texture_size(screen_depth));
  float r = clamp(under * 0.006, 0.0, 0.025);
  float3 seen = sky ? water_colour : col;
  if (!sky && r > 0.001) {
    float3 sum = col;
    for (int k = 0; k < 8; ++k) {
      float a = float(k) * 0.785 + 0.4;
      sum += shownAt(pin.pass_uv + float2(cos(a), sin(a)) * r * float2(size.y / size.x, 1.0));
    }
    seen = sum / 9.0;
  }
  float clarity = max(water_info.y, 0.05);
  seen = lerp(seen, water_colour, 1.0 - exp2(-under / clarity));
  // its shore: the last centimetres clear
  float3 N = normalize(float3(-planeWaves(P.xy), 1.0));
  float3 surf = waterReflectAt(pin, seen, P, N);
  return lerp(col, surf, smoothstep(0.0, 0.04, under));
}

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  float FAR= 1000;
  float NEAR = 0.1;

  float sampleDepthFloat= read_depth(screen_depth, pin.pass_uv, NEAR, FAR);

  bool drawSky= sampleDepthFloat> 0.9999;

  float3 colAlbedo= screen_albedo.Sample(pin.pass_uv).xyz;
  float3 colEmission= screen_emission.Sample(pin.pass_uv).xyz;

  float3 hdrColor= colEmission * colAlbedo;

  if(bloom == 1){
    float3 colBloom= screen_bloom.Sample(pin.pass_uv).xyz;
    hdrColor += colBloom * bloom_intensity;
  }

  hdrColor= min(hdrColor, float3(32.0));

  float3 mapped= float3(1.0) - exp(-hdrColor * max(exposure, 0.0));

  mapped= pow(max(mapped, float3(0.0)), float3(1.0 / max(gamma, 0.01)));

  float3 outColor= mapped;
  if(drawSky){
    // the view ray through this pixel, the sky that way
    float2 ndc = pin.pass_uv * 2.0 - 1.0;
    float4 pNear = mul(float4(ndc, -1.0, 1.0), invViewProj);
    float4 pFar = mul(float4(ndc, 1.0, 1.0), invViewProj);
    float3 dir = normalize(pFar.xyz / pFar.w - pNear.xyz / pNear.w);
    outColor = skyIn(pin, dir, true, true);
  } else {
    float4 nb = screen_normal.Sample(pin.pass_uv);
    if (nb.w < -0.5) {
      outColor = colAlbedo;
    } else if (nb.w > 2.5) {
      float lit = smoothstep(0.4, 1.0, max(colEmission.r, max(colEmission.g, colEmission.b)));
      outColor = carReflect(pin, outColor, screen_position.Sample(pin.pass_uv).xyz, normalize(nb.xyz),
                            clamp(nb.w - 3.0, 0.0, 1.0), lit);
    } else if (nb.w > 1.5) {
      outColor = waterReflect(pin, outColor, pin.pass_uv, normalize(nb.xyz));
    }
  }
  if (water_plane == 1) {
    outColor = waterPlane(pin, outColor, drawSky);
  }
  outColor = sunGlare(pin, outColor);

  #ifdef ENV_MODE_DEBUG
    int2 dbgSz= texture_size(screen_debug);
    int2 dbgPix= debug_pix(pin.pass_uv, dbgSz);
    float4 colDebug= fetch_debug(dbgPix);
    float centerDepthRaw= fetch_depth_raw(dbgPix);

    float3 contourCol= float3(0.0);
    float outline= editor_sel_outline(
      pin.pass_uv, centerDepthRaw, NEAR, FAR, contourCol);
    if (outline > 0.5) {
      pout.fragColor= float4(contourCol, 1.0);
      return pout;
    }

    if (debug_is_grid_overlay(colDebug)) {
      pout.fragColor= float4(debug_apply_grid_overlay(outColor, colDebug.rgb), 1.0);
      return pout;
    }

    if (debug_is_decorative_overlay(colDebug)) {
      pout.fragColor= float4(
        debug_apply_decorative_overlay(outColor, colDebug.rgb), 1.0);
      return pout;
    }

    if (debug_is_wire_overlay(colDebug)) {
      pout.fragColor= float4(
        debug_apply_wire_overlay(outColor, colDebug.rgb, colDebug.a), 1.0);
      return pout;
    }
  #endif

  pout.fragColor = float4(outColor, 1.0);
  return pout;
}
