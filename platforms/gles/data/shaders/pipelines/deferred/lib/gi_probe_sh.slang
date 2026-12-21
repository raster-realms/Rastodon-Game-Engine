#pragma once
static const int GI_SH_COEFF_COUNT = 9;
static const int GI_MAX_RC_CASCADES = 4;

float gi_sh_basis(int i, float3 d)
{
  float x = d.x;
  float y = d.y;
  float z = d.z;
  if (i == 0) {
    return 0.282095;
  }
  if (i == 1) {
    return 0.488603 * y;
  }
  if (i == 2) {
    return 0.488603 * z;
  }
  if (i == 3) {
    return 0.488603 * x;
  }
  if (i == 4) {
    return 1.092548 * x * y;
  }
  if (i == 5) {
    return 1.092548 * y * z;
  }
  if (i == 6) {
    return 0.315392 * (3.0 * z * z - 1.0);
  }
  if (i == 7) {
    return 1.092548 * x * z;
  }
  return 0.546274 * (x * x - y * y);
}

float3 gi_eval_sh9(float3 shCoeffs[GI_SH_COEFF_COUNT], float3 n)
{
  float3 nrm = normalize(n);
  float3 acc = float3(0.0);
  for (int i = 0; i < GI_SH_COEFF_COUNT; ++i) {
    acc += shCoeffs[i] * gi_sh_basis(i, nrm);
  }
  return max(acc, float3(0.0));
}

float gi_smooth01(float t)
{
  return t * t * (3.0 - 2.0 * t);
}

float3 gi_probe_sh_uvw_rc(float3 probeIdx,
                        int coeff,
                        float3 texDimsXY,
                        float zBase,
                        float texDepthZ)
{
  float layer =
    zBase + floor(probeIdx.z) * float(GI_SH_COEFF_COUNT) + float(coeff) + 0.5;
  return float3((probeIdx.x + 0.5) / texDimsXY.x,
              (probeIdx.y + 0.5) / texDimsXY.y,
              layer / texDepthZ);
}

bool gi_fetch_sh_coeffs_cascade(Sampler3D shVol,
                                float3 worldPos,
                                float3 boundsMin,
                                float3 boundsMax,
                                float3 probeDimsFine,
                                float texDepthZ,
                                int cascade,
                                float gi_cascade_z_offsets[GI_MAX_RC_CASCADES],
                                out float3 shCoeffs[GI_SH_COEFF_COUNT])
{
  float3 ext = boundsMax - boundsMin;
  if (any(ext <= float3(0.0))) {
    for (int c = 0; c < GI_SH_COEFF_COUNT; ++c) {
      shCoeffs[c] = float3(0.0);
    }
    return false;
  }

  float scale = exp2(float(cascade));
  float3 probeDimsC = max(floor(probeDimsFine / scale), float3(1.0));
  float zBase = gi_cascade_z_offsets[cascade];
  float3 texDimsXY = float3(probeDimsFine.x, probeDimsFine.y, texDepthZ);

  float3 gridPos = (worldPos - boundsMin) / ext * probeDimsC - float3(0.5);
  float3 baseProbe = floor(gridPos);
  float3 alpha = gridPos - baseProbe;
  alpha = float3(gi_smooth01(alpha.x), gi_smooth01(alpha.y), gi_smooth01(alpha.z));

  for (int c = 0; c < GI_SH_COEFF_COUNT; ++c) {
    shCoeffs[c] = float3(0.0);
  }
  float wSum = 0.0;

  for (int i = 0; i < 8; ++i) {
    float3 offs = float3(float(i & 1), float((i >> 1) & 1), float((i >> 2) & 1));
    float3 probeIdx = baseProbe + offs;
    if (any(probeIdx < float3(0.0)) ||
        any(probeIdx >= probeDimsC)) {
      continue;
    }
    float wx = ((i & 1) != 0) ? alpha.x : (1.0 - alpha.x);
    float wy = (((i >> 1) & 1) != 0) ? alpha.y : (1.0 - alpha.y);
    float wz = (((i >> 2) & 1) != 0) ? alpha.z : (1.0 - alpha.z);
    float w = wx * wy * wz;
    for (int c = 0; c < GI_SH_COEFF_COUNT; ++c) {
      float3 uvw = gi_probe_sh_uvw_rc(probeIdx, c, texDimsXY, zBase, texDepthZ);
      uvw = clamp(uvw, float3(0.0001), float3(0.9999));
      shCoeffs[c] += shVol.Sample(uvw).rgb * w;
    }
    wSum += w;
  }

  if (wSum <= 0.0) {
    return false;
  }
  for (int c = 0; c < GI_SH_COEFF_COUNT; ++c) {
    shCoeffs[c] /= wSum;
  }
  return true;
}

float3 gi_sample_radiance_cascades(Sampler3D shVol,
                                 float3 worldPos,
                                 float3 normal,
                                 float3 boundsMin,
                                 float3 boundsMax,
                                 float3 probeDimsFine,
                                 float texDepthZ,
                                 int cascadeCount,
                                 float gi_cascade_z_offsets[GI_MAX_RC_CASCADES],
                                 float reflectionMix,
                                 float3 viewPos)
{
  float3 shCoeffs[GI_SH_COEFF_COUNT];
  if (!gi_fetch_sh_coeffs_cascade(
        shVol,
        worldPos,
        boundsMin,
        boundsMax,
        probeDimsFine,
        texDepthZ,
        0,
        gi_cascade_z_offsets,
        shCoeffs)) {
    return float3(0.0);
  }

  int coarseCi = cascadeCount - 1;
  if (cascadeCount > 1) {
    float3 ext = boundsMax - boundsMin;
    float cellSize = length(ext / max(probeDimsFine, float3(1.0)));
    float distToCam = length(viewPos - worldPos);
    float coarseT = smoothstep(cellSize * 8.0, cellSize * 32.0, distToCam);

    float3 shCoarse[GI_SH_COEFF_COUNT];
    if (coarseT > 0.001 &&
        gi_fetch_sh_coeffs_cascade(shVol,
                                   worldPos,
                                   boundsMin,
                                   boundsMax,
                                   probeDimsFine,
                                   texDepthZ,
                                   coarseCi,
                                   gi_cascade_z_offsets,
                                   shCoarse)) {
      for (int c = 0; c < GI_SH_COEFF_COUNT; ++c) {
        shCoeffs[c] = lerp(shCoeffs[c], shCoarse[c], coarseT);
      }
    }
  }

  float3 N = normalize(normal);
  float3 diffuse = gi_eval_sh9(shCoeffs, N);
  float reflMix = clamp(reflectionMix, 0.0, 1.0);
  if (reflMix <= 1e-4) {
    return diffuse;
  }
  float3 V = normalize(viewPos - worldPos);
  return lerp(diffuse, gi_eval_sh9(shCoeffs, reflect(-V, N)), reflMix);
}
