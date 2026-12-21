struct Varyings
{
  float4 clip : SV_Position;
};

struct Targets
{
  float4 fragDiffColor : SV_Target0;
};

uniform float decal_alpha;
uniform float4 decal_uv; // scale (x across, y along) and offset
uniform Sampler2D uAlbedo;
uniform int hasAlbedo;
uniform Sampler2D screen_position;
uniform Sampler2D screen_normal;
uniform float3 tr_pos;
uniform float4 tr_rot;
uniform float3x3 tr_scl;

float3 quat_mult_vec3(float3 v, float4 q)
{
  return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v);
}

[shader("fragment")]
Targets main(Varyings pin)
{
  Targets pout = {};
  float4 gpos = screen_position.Load(int3(int2(pin.clip.xy), 0));
  if (gpos.w < 0.5) {
    discard;
  }

  float3 rel = gpos.xyz - tr_pos;
  float3 unrot = quat_mult_vec3(rel, float4(-tr_rot.xyz, tr_rot.w));
  // (the inverse of tr_scl)
  float3 across = cross(tr_scl[1], tr_scl[2]);
  float3 local = float3(dot(unrot, across), dot(unrot, cross(tr_scl[2], tr_scl[0])), dot(unrot, cross(tr_scl[0], tr_scl[1]))) /
                 dot(tr_scl[0], across);
  float3 absLocal = abs(local);
  if (absLocal.x > 1.0 || absLocal.y > 1.0 || absLocal.z > 1.0) {
    discard;
  }

  float3 gnormal = screen_normal.Load(int3(int2(pin.clip.xy), 0)).xyz;
  float3 projDir = quat_mult_vec3(float3(0.0, 1.0, 0.0), tr_rot);
  if (dot(normalize(gnormal), normalize(-projDir)) < 0.15) {
    discard;
  }

  float2 pass_uv = (local.xz * 0.5 + 0.5) * decal_uv.xy + decal_uv.zw;
  float4 col;
  if (hasAlbedo != 0) {
    col = uAlbedo.Sample(pass_uv);
    col.a *= decal_alpha;
    if (col.a < 0.01) {
      discard;
    }
  } else {
    float2 c = pass_uv * 2.0 - 1.0;
    float d = dot(c, c);
    if (d > 1.0) {
      discard;
    }
    col = float4(0.12, 0.48, 0.92, decal_alpha * (1.0 - d));
  }

  pout.fragDiffColor = col;
  return pout;
}
