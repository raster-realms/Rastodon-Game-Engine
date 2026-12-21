// made from ui.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D ui_tex;

uniform vec4 col_foreground;
uniform vec4 col_background;
uniform vec4 col_stroke;
uniform vec4 bounds2d;
struct Targets_0
{
    vec4 fragColor_0;
};

Targets_0 Targets_x24init_0(vec4 fragColor_1)
{
    Targets_0 _S1;
    _S1.fragColor_0 = fragColor_1;
    return _S1;
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_tex_coord;

flat in int ui_draw_mode;

void main()
{
    const vec4 _S2 = vec4(0.0);
    Targets_0 pout_0 = Targets_x24init_0(_S2);
    vec4 color_0;
    if(ui_draw_mode == 4)
    {
        float _S3 = (texture((ui_tex), (pass_tex_coord))).x;
        if(_S3 < 1.0)
        {
            color_0 = mix(col_background, col_foreground, vec4(_S3));
        }
        else
        {
            color_0 = col_foreground;
        }
    }
    else
    {
        if(ui_draw_mode == 2)
        {
            color_0 = col_stroke;
        }
        else
        {
            if(ui_draw_mode == 1)
            {
                color_0 = col_background;
            }
            else
            {
                if(ui_draw_mode == 3)
                {
                    color_0 = (texture((ui_tex), (pass_tex_coord)));
                }
                else
                {
                    color_0 = _S2;
                }
            }
        }
    }
    bool _S4;
    if((gl_FragCoord.x) < (bounds2d[0]))
    {
        _S4 = true;
    }
    else
    {
        _S4 = (gl_FragCoord.x) > (bounds2d[2]);
    }
    if(_S4)
    {
        discard;
    }
    if((gl_FragCoord.y) < (bounds2d[1]))
    {
        _S4 = true;
    }
    else
    {
        _S4 = (gl_FragCoord.y) > (bounds2d[3]);
    }
    if(_S4)
    {
        discard;
    }
    pout_0.fragColor_0 = color_0;
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

