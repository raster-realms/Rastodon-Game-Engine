#define UI_DRAWMODE_TEXT 4

#include "common/ui/lib/ui_varyings.slang"

struct VertexIn
{
  [[vk::location(0)]] float3 pos : POS;
  [[vk::location(1)]] float4x4 transform : TRANSFORM;
  [[vk::location(5)]] float4 uvs : UVS;
};

//pass

//UNIFORMS
uniform int draw_mode;//int

[shader("vertex")]
UiVaryings main(VertexIn vin)
{
  UiVaryings vout = {};
  vout.ui_draw_mode= draw_mode;

  if(draw_mode == UI_DRAWMODE_TEXT)
  {
    vout.pass_tex_coord= float2(vin.uvs.x, vin.uvs.w);//uv0
    if(vin.pos.z== 1.0) vout.pass_tex_coord=  float2(vin.uvs.z, vin.uvs.w);//uv1;
    else if(vin.pos.z== 2.0) vout.pass_tex_coord=  float2(vin.uvs.x, vin.uvs.y);//uv2;
    else if(vin.pos.z== 3.0) vout.pass_tex_coord=  float2(vin.uvs.z, vin.uvs.y);//uv3;
  }
  else
  {
    //tex coord
    vout.pass_tex_coord= float2(vin.uvs.x, vin.uvs.y);//uv0
    if(vin.pos.z== 1.0) vout.pass_tex_coord=  float2(vin.uvs.z, vin.uvs.y);//uv1;
    else if(vin.pos.z== 2.0) vout.pass_tex_coord=  float2(vin.uvs.x, vin.uvs.w);//uv2;
    else if(vin.pos.z== 3.0) vout.pass_tex_coord=  float2(vin.uvs.z, vin.uvs.w);//uv3;
  }

  //transform vertices
  vout.clip = mul(float4(vin.pos.x, vin.pos.y, 0.0, 1.0), vin.transform);
  return vout;
}
