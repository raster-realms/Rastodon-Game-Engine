#pragma once
#include "common/lib/matrix.slang"

float3 quatMultVec3 (float3 v, float4 quattt) {
  return v + cross(quattt.xyz, cross(quattt.xyz, v) + v * quattt.w) * 2.0;
}

void constr_transform(inout float4x4 transform, inout float4x4 rotmat, float3 pos, float4 rot, float3x3 scal)
{
  transform= mat4_identity();
  rotmat= mat4_identity();
  mat4_setRot(transform, rot[0], rot[1], rot[2], rot[3]);
  rotmat= transform;
  mat4_scale(transform, scal);
  mat4_setPos(transform, pos);
}

void constr_transform(inout float4x4 transform, float3 pos, float4 rot, float3x3 scal)
{
  transform= mat4_identity();

  mat4_setRot(transform, rot[0], rot[1], rot[2], rot[3]);
  mat4_scale(transform, scal);
  mat4_setPos(transform, pos);
}

// transform vector with perspective defide
float3 persp_transform_vec(float3 vec, float4x4 mat){
  float4 vecRes= mul(float4(vec.x, vec.y, vec.z, 1.0), mat);//viewdepth;
  return vecRes.xyz/vecRes.w;
}

float4x4 constrTBN(float3 upVec, float3 indep)
{
  float3 b1= cross(upVec, indep);
  float3 b2= normalize(cross(upVec, b1));
  b1= normalize(cross(upVec, b2));
  return float4x4(float4(b2, 0.0), float4(b1, 0.0), float4(upVec, 0.0), float4(0.0, 0.0, 0.0, 1.0));
  //return mat4();
}
