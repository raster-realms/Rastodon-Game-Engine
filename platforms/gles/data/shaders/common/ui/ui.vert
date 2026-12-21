// made from ui.vert.slang by shader_tool, change that one
// knows:
uniform int draw_mode;
struct UiVaryings_0
{
    vec4 clip_0;
    vec2 pass_tex_coord_0;
    int ui_draw_mode_0;
};

UiVaryings_0 UiVaryings_x24init_0(vec4 clip_1, vec2 pass_tex_coord_1, int ui_draw_mode_1)
{
    UiVaryings_0 _S1;
    _S1.clip_0 = clip_1;
    _S1.pass_tex_coord_0 = pass_tex_coord_1;
    _S1.ui_draw_mode_0 = ui_draw_mode_1;
    return _S1;
}

out vec2 pass_tex_coord;

flat out int ui_draw_mode;

layout(location = 0) in vec3 pos;

layout(location = 1) in mat4x4 transform;

layout(location = 5) in vec4 uvs;

void main()
{
    UiVaryings_0 vout_0 = UiVaryings_x24init_0(vec4(0.0), vec2(0.0), 0);
    vout_0.ui_draw_mode_0 = draw_mode;
    if((draw_mode) == 4)
    {
        vout_0.pass_tex_coord_0 = vec2(uvs.x, uvs.w);
        if((pos.z) == 1.0)
        {
            vout_0.pass_tex_coord_0 = vec2(uvs.z, uvs.w);
        }
        else
        {
            if((pos.z) == 2.0)
            {
                vout_0.pass_tex_coord_0 = vec2(uvs.x, uvs.y);
            }
            else
            {
                if((pos.z) == 3.0)
                {
                    vout_0.pass_tex_coord_0 = vec2(uvs.z, uvs.y);
                }
            }
        }
    }
    else
    {
        vout_0.pass_tex_coord_0 = vec2(uvs.x, uvs.y);
        if((pos.z) == 1.0)
        {
            vout_0.pass_tex_coord_0 = vec2(uvs.z, uvs.y);
        }
        else
        {
            if((pos.z) == 2.0)
            {
                vout_0.pass_tex_coord_0 = vec2(uvs.x, uvs.w);
            }
            else
            {
                if((pos.z) == 3.0)
                {
                    vout_0.pass_tex_coord_0 = vec2(uvs.z, uvs.w);
                }
            }
        }
    }
    vout_0.clip_0 = (((transform) * (vec4(pos.x, pos.y, 0.0, 1.0))));
    UiVaryings_0 _S2 = vout_0;
    gl_Position = vout_0.clip_0;
    pass_tex_coord = _S2.pass_tex_coord_0;
    ui_draw_mode = _S2.ui_draw_mode_0;
    return;
}

