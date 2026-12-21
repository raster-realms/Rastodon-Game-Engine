#include "common/lib/screen_varyings.slang"

struct Targets
{
  float4 fragPosLife : SV_Target0;
  float4 fragVelRot : SV_Target1;
};

uniform Sampler2D uPosLife;
uniform Sampler2D uVelRot;
uniform Sampler2D uExtra;
uniform Sampler2D uSpawnPosLife;
uniform Sampler2D uSpawnVelRot;
uniform float3 gravity;
uniform float dt;

[shader("fragment")]
Targets main(ScreenVaryings pin)
{
  Targets pout = {};
  int2 coord = int2(pin.clip.xy);
  float4 spawnPL = uSpawnPosLife.Load(int3(coord, 0));
  float4 spawnVR = uSpawnVelRot.Load(int3(coord, 0));
  float4 extra = uExtra.Load(int3(coord, 0));
  if (spawnPL.w > 0.0) {
    pout.fragPosLife = spawnPL;
    pout.fragVelRot = spawnVR;
    return pout;
  }

  float4 pl = uPosLife.Load(int3(coord, 0));
  float4 vr = uVelRot.Load(int3(coord, 0));
  if (pl.w <= 0.0) {
    pout.fragPosLife = float4(0.0);
    pout.fragVelRot = float4(0.0);
    return pout;
  }

  vr.xyz += gravity * dt;
  pl.xyz += vr.xyz * dt;
  vr.w += extra.x * dt;
  pl.w -= dt;
  pout.fragPosLife = pl;
  pout.fragVelRot = vr;
  return pout;
}
