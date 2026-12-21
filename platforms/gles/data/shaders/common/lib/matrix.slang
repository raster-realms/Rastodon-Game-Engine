#pragma once
/*
notes:
  * first index in matrix index operator is for column - it is always column first!
  * in the cpp library the first index is the row!
*/

//getters
float4 mat4_right(float4x4 matrix) { return matrix[0]; }
float4 mat4_up(float4x4 matrix) { return matrix[1]; }
float4 mat4_dir(float4x4 matrix) { return matrix[2]; }
float4 mat4_offset(float4x4 matrix) { return matrix[3]; }

//mutators
float4x4 mat4_identity()
{
  return float4x4(
    float4(1.0, 0.0, 0.0, 0.0),
    float4(0.0, 1.0, 0.0, 0.0),
    float4(0.0, 0.0, 1.0, 0.0),
    float4(0.0, 0.0, 0.0, 1.0)
  );
}

void mat4_scale(inout float4x4 matrix, float3x3 factor)
{
  float4x4 m= mat4_identity();

  m[0][0] = factor[0][0];
  m[0][1] = factor[0][1];
  m[0][2] = factor[0][2];

  m[1][0] = factor[1][0];
  m[1][1] = factor[1][1];
  m[1][2] = factor[1][2];

  m[2][0] = factor[2][0];
  m[2][1] = factor[2][1];
  m[2][2] = factor[2][2];

  matrix = mul(m, matrix);
}

void mat4_setPos(inout float4x4 matrix, float3 pos)
{
  matrix[3] = float4(pos.x, pos.y, pos.z, matrix[3][3]);
}

void mat4_setRot(inout float4x4 matrix, float qx, float qy, float qz, float qw)
{
  float sx = qx * qx,
    sy = qy * qy,
    sz = qz * qz,
    sw = qw * qw,
    inv = 1.0f / (sx + sy + sz + sw);

  matrix[0][0] = ( sx - sy - sz + sw) * inv;//e00
  matrix[1][1] = (-sx + sy - sz + sw) * inv;//e11
  matrix[2][2] = (-sx - sy + sz + sw) * inv;//e22
  inv *= 2.0f;

  float t1 = qx * qy;
  float t2 = qz * qw;
  matrix[0][1] = (t1 + t2) * inv;//e10
  matrix[1][0] = (t1 - t2) * inv;//e01

  t1 = qx * qz;
  t2 = qy * qw;
  matrix[0][2] = (t1 - t2) * inv;//e20
  matrix[2][0] = (t1 + t2) * inv;//e02

  t1 = qy * qz;
  t2 = qx * qw;
  matrix[1][2] = (t1 + t2) * inv;//e21
  matrix[2][1] = (t1 - t2) * inv;//e12
}
