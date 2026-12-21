#pragma once
#define MAX_JOINTS 64

#ifdef GPU_SKIN_TEXTURE

#define SKIN_ANIM_BONE_ROW_STRIDE 3.0
#define SKIN_ANIM_FRAME_TEXEL_STRIDE 3.0

uniform Sampler2D jointAnimTex;
uniform int useJointAnimTex;
uniform float skinAnimFrameCount;

uniform float4x4 jointTransforms[MAX_JOINTS];

static float g_animFrame0;
static float g_animBlend;
#ifdef GPU_SKIN_PALETTE_INSTANCED
static float g_skinPaletteRow;
#endif

void set_skin_anim_params(const float frame0, const float blend)
{
  g_animFrame0 = floor(frame0 + 0.001);
  g_animBlend = blend;
}

#ifdef GPU_SKIN_PALETTE_INSTANCED
void set_skin_palette_row(const float paletteRow)
{
  g_skinPaletteRow = floor(paletteRow + 0.001);
}
#endif

#ifdef GPU_SKIN_PALETTE_INSTANCED

float f16_to_f32(uint bits)
{
  uint sign = (bits >> 15) & 1u;
  uint exponent = (bits >> 10) & 0x1Fu;
  uint mantissa = bits & 0x3FFu;
  if (exponent == 0u) {
    if (mantissa == 0u) {
      return sign != 0u ? -0.0 : 0.0;
    }
    return (sign != 0u ? -1.0 : 1.0) * exp2(-14.0) * (float(mantissa) / 1024.0);
  }
  if (exponent == 31u) {
    return mantissa != 0u ? 0.0 / 0.0 : (sign != 0u ? -1.0 / 0.0 : 1.0 / 0.0);
  }
  uint fexp = exponent + 112u;
  uint fbits = (sign << 31) | (fexp << 23) | (mantissa << 13);
  return asfloat(fbits);
}

float2 unpack_f16_pair(float channel)
{
  uint word = asuint(channel);
  return float2(f16_to_f32(word & 0xFFFFu), f16_to_f32(word >> 16));
}

float4x4 mat4_from_pos_quat_scale(float3 t, float4 q, float s)
{
  float x2 = q.x + q.x;
  float y2 = q.y + q.y;
  float z2 = q.z + q.z;
  float xx = q.x * x2;
  float yy = q.y * y2;
  float zz = q.z * z2;
  float xy = q.x * y2;
  float xz = q.x * z2;
  float yz = q.y * z2;
  float wx = q.w * x2;
  float wy = q.w * y2;
  float wz = q.w * z2;
  float4x4 m = float4x4(float4(1.0 - (yy + zz), xy + wz, xz - wy, 0.0),
                float4(xy - wz, 1.0 - (xx + zz), yz + wx, 0.0),
                float4(xz + wy, yz - wx, 1.0 - (xx + yy), 0.0),
                float4(t, 1.0));
  m[0].xyz *= s;
  m[1].xyz *= s;
  m[2].xyz *= s;
  return m;
}

float4x4 fetch_joint_palette_transform(int joint_idx)
{
  int paletteRow = int(g_skinPaletteRow);
  float4 texel = jointAnimTex.Load(int3(int2(joint_idx, paletteRow), 0));
  float2 p01 = unpack_f16_pair(texel.x);
  float2 p2s = unpack_f16_pair(texel.y);
  float2 q01 = unpack_f16_pair(texel.z);
  float2 q23 = unpack_f16_pair(texel.w);
  float3 jpos = float3(p01.x, p01.y, p2s.x);
  float jscale = p2s.y;
  float4 jquat = normalize(float4(q01.x, q01.y, q23.x, q23.y));
  return mat4_from_pos_quat_scale(jpos, jquat, jscale);
}
#endif

void fetch_joint_rows_frame(const int joint_idx,
                            const int frame_i,
                            out float4 row0,
                            out float4 row1,
                            out float4 row2)
{
  for (int ri = 0; ri < 3; ++ri) {
    float x = float(frame_i) * SKIN_ANIM_FRAME_TEXEL_STRIDE + float(ri) + 0.5;
    float y = float(joint_idx) * SKIN_ANIM_BONE_ROW_STRIDE + float(ri) + 0.5;
    float4 t = jointAnimTex.Load(int3(int2(int(x), int(y)), 0));
    if (ri == 0) {
      row0 = t;
    } else if (ri == 1) {
      row1 = t;
    } else {
      row2 = t;
    }
  }
}

float4 apply_joint_rows_position(const float4 row0,
                               const float4 row1,
                               const float4 row2,
                               const float3 pos)
{
  float4 v = float4(pos, 1.0);
  return float4(dot(row0, v), dot(row1, v), dot(row2, v), 1.0);
}

float3 apply_joint_rows_direction(const float4 row0,
                                const float4 row1,
                                const float4 row2,
                                const float3 dir)
{
  return float3(dot(row0.xyz, dir), dot(row1.xyz, dir), dot(row2.xyz, dir));
}

float4 apply_joint_rows(const float4 row0,
                      const float4 row1,
                      const float4 row2,
                      const float4 vec)
{
  return apply_joint_rows_position(row0, row1, row2, vec.xyz);
}

void fetch_joint_rows_blended(const int joint_idx,
                              out float4 row0,
                              out float4 row1,
                              out float4 row2)
{
  int frame0_i = int(g_animFrame0);
  float4 f0_r0;
  float4 f0_r1;
  float4 f0_r2;
  fetch_joint_rows_frame(joint_idx, frame0_i, f0_r0, f0_r1, f0_r2);

  if (g_animBlend <= 0.00001 || skinAnimFrameCount <= 1.0) {
    row0 = f0_r0;
    row1 = f0_r1;
    row2 = f0_r2;
    return;
  }

  int last_frame_i = int(skinAnimFrameCount) - 1;
  int frame1_i = frame0_i + 1;
  if (frame1_i > last_frame_i) {
    row0 = f0_r0;
    row1 = f0_r1;
    row2 = f0_r2;
    return;
  }

  float4 f1_r0;
  float4 f1_r1;
  float4 f1_r2;
  fetch_joint_rows_frame(joint_idx, frame1_i, f1_r0, f1_r1, f1_r2);
  row0 = lerp(f0_r0, f1_r0, g_animBlend);
  row1 = lerp(f0_r1, f1_r1, g_animBlend);
  row2 = lerp(f0_r2, f1_r2, g_animBlend);
}

float4x4 fetch_joint_transform(const int joint_idx)
{
  if (useJointAnimTex == 0) {
    return jointTransforms[joint_idx];
  }

#ifdef GPU_SKIN_PALETTE_INSTANCED
  return fetch_joint_palette_transform(joint_idx);
#else
  float4 row0;
  float4 row1;
  float4 row2;
  fetch_joint_rows_blended(joint_idx, row0, row1, row2);
  float4x4 result;
  result[0] = float4(row0.x, row1.x, row2.x, 0.0);
  result[1] = float4(row0.y, row1.y, row2.y, 0.0);
  result[2] = float4(row0.z, row1.z, row2.z, 0.0);
  result[3] = float4(row0.w, row1.w, row2.w, 1.0);
  return result;
#endif
}

float4 skin_transform_joint_gpu(const int joint_idx, const float4 vec)
{
  return mul(vec, fetch_joint_transform(joint_idx));
}

#else

uniform float4x4 jointTransforms[MAX_JOINTS];

float4x4 fetch_joint_transform(const int joint_idx)
{
  return jointTransforms[joint_idx];
}

void set_skin_anim_params(const float frame0, const float blend)
{
}

#endif

float4 skin_vector(const float4 vec, const float3 joint_indices, const float3 joint_weights)
{
  float4 skin_vec = float4(0.0);
  if (joint_indices.x != -1.0) {
#ifdef GPU_SKIN_TEXTURE
    if (useJointAnimTex != 0) {
      skin_vec += joint_weights.x *
                  skin_transform_joint_gpu(int(joint_indices.x), vec);
    } else
#endif
    {
      skin_vec += joint_weights.x *
                  (mul(vec, fetch_joint_transform(int(joint_indices.x))));
    }
  }
  if (joint_indices.y != -1.0) {
#ifdef GPU_SKIN_TEXTURE
    if (useJointAnimTex != 0) {
      skin_vec += joint_weights.y *
                  skin_transform_joint_gpu(int(joint_indices.y), vec);
    } else
#endif
    {
      skin_vec += joint_weights.y *
                  (mul(vec, fetch_joint_transform(int(joint_indices.y))));
    }
  }
  if (joint_indices.z != -1.0) {
#ifdef GPU_SKIN_TEXTURE
    if (useJointAnimTex != 0) {
      skin_vec += joint_weights.z *
                  skin_transform_joint_gpu(int(joint_indices.z), vec);
    } else
#endif
    {
      skin_vec += joint_weights.z *
                  (mul(vec, fetch_joint_transform(int(joint_indices.z))));
    }
  }
  return skin_vec;
}

void skin_vectors(const float4 pos_vec,
                  const float4 normal_vec,
                  const float3 joint_indices,
                  const float3 joint_weights,
                  out float4 skin_pos,
                  out float4 skin_normal)
{
  skin_pos = float4(0.0);
  float3 skin_norm = float3(0.0);
  const float3 norm_dir = normal_vec.xyz;

  if (joint_indices.x != -1.0) {
#ifdef GPU_SKIN_TEXTURE
    if (useJointAnimTex != 0) {
      float4x4 jm = fetch_joint_transform(int(joint_indices.x));
      skin_pos += joint_weights.x * (mul(pos_vec, jm));
      skin_norm += joint_weights.x * (mul(float4(norm_dir, 0.0), jm)).xyz;
    } else
#endif
    {
      float4x4 jm = fetch_joint_transform(int(joint_indices.x));
      skin_pos += joint_weights.x * (mul(pos_vec, jm));
      skin_norm += joint_weights.x * (mul(float4(norm_dir, 0.0), jm)).xyz;
    }
  }
  if (joint_indices.y != -1.0) {
#ifdef GPU_SKIN_TEXTURE
    if (useJointAnimTex != 0) {
      float4x4 jm = fetch_joint_transform(int(joint_indices.y));
      skin_pos += joint_weights.y * (mul(pos_vec, jm));
      skin_norm += joint_weights.y * (mul(float4(norm_dir, 0.0), jm)).xyz;
    } else
#endif
    {
      float4x4 jm = fetch_joint_transform(int(joint_indices.y));
      skin_pos += joint_weights.y * (mul(pos_vec, jm));
      skin_norm += joint_weights.y * (mul(float4(norm_dir, 0.0), jm)).xyz;
    }
  }
  if (joint_indices.z != -1.0) {
#ifdef GPU_SKIN_TEXTURE
    if (useJointAnimTex != 0) {
      float4x4 jm = fetch_joint_transform(int(joint_indices.z));
      skin_pos += joint_weights.z * (mul(pos_vec, jm));
      skin_norm += joint_weights.z * (mul(float4(norm_dir, 0.0), jm)).xyz;
    } else
#endif
    {
      float4x4 jm = fetch_joint_transform(int(joint_indices.z));
      skin_pos += joint_weights.z * (mul(pos_vec, jm));
      skin_norm += joint_weights.z * (mul(float4(norm_dir, 0.0), jm)).xyz;
    }
  }

  skin_normal = float4(skin_norm, 0.0);
}
