#define UI_DRAWMODE_SOLIDBOX 1
#define UI_DRAWMODE_LINES 2
#define UI_DRAWMODE_IMAGE 3
#define UI_DRAWMODE_TEXT 4

#include "common/ui/lib/ui_varyings.slang"

struct Targets
{
  float4 fragColor : SV_Target0;
};

//UNIFORMS

//samplers
uniform Sampler2D ui_tex;

//vec4 vars
uniform float4 col_foreground;
uniform float4 col_background;
uniform float4 col_stroke;
uniform float4 bounds2d;

[shader("fragment")]
Targets main(UiVaryings pin)
{
  Targets pout = {};
  float4 color= float4(0.0);

  if(pin.ui_draw_mode == UI_DRAWMODE_TEXT)//drawing text
  {
    color= ui_tex.Sample(pin.pass_tex_coord);
    //color= vec4(col_foreground.xyz, color.a);
    if( color.r< 1.0)
    {
      color= lerp(col_background, col_foreground, color.r);
    }
    else{
      color= col_foreground;
    }
  }
  else if(pin.ui_draw_mode == UI_DRAWMODE_LINES)
  {
    color= col_stroke;
  }
  else if(pin.ui_draw_mode == UI_DRAWMODE_SOLIDBOX)
  {
    color= col_background;
  }
  else if(pin.ui_draw_mode == UI_DRAWMODE_IMAGE)
  {
    color= ui_tex.Sample(pin.pass_tex_coord);
    //mix with background color, if alpha is present;
  }

  //clip to bounds
  if(pin.clip.x< bounds2d[0] || pin.clip.x> bounds2d[2]) discard;
  if(pin.clip.y< bounds2d[1] || pin.clip.y> bounds2d[3]) discard;

  pout.fragColor= color;
  return pout;
}
