#include "common/lib/screen_varyings.slang"

struct VertexIn
{
  [[vk::location(0)]] float2 pos : POS;
};

[shader("vertex")]
ScreenVaryings main(VertexIn vin)
{
  ScreenVaryings vout = {};
  vout.pass_pos= vin.pos;
  vout.pass_uv= float2(vin.pos.x/2.0+0.5, vin.pos.y/2.0+0.5);//(pos/2.0)+vec2(0.5,0.5);
  vout.clip= float4(vin.pos.x, vin.pos.y, 0.0, 1.0);
  return vout;
}
