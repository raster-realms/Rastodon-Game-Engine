// made from screen.vert.slang by shader_tool, change that one
// knows:
struct ScreenVaryings_0
{
    vec4 clip_0;
    vec2 pass_pos_0;
    vec2 pass_uv_0;
};

ScreenVaryings_0 ScreenVaryings_x24init_0(vec4 clip_1, vec2 pass_pos_1, vec2 pass_uv_1)
{
    ScreenVaryings_0 _S1;
    _S1.clip_0 = clip_1;
    _S1.pass_pos_0 = pass_pos_1;
    _S1.pass_uv_0 = pass_uv_1;
    return _S1;
}

out vec2 pass_pos;

out vec2 pass_uv;

layout(location = 0) in vec2 pos;

void main()
{
    const vec2 _S2 = vec2(0.0);
    ScreenVaryings_0 vout_0 = ScreenVaryings_x24init_0(vec4(0.0), _S2, _S2);
    vout_0.pass_pos_0 = pos;
    vout_0.pass_uv_0 = vec2(pos.x / 2.0 + 0.5, pos.y / 2.0 + 0.5);
    vout_0.clip_0 = vec4(pos.x, pos.y, 0.0, 1.0);
    ScreenVaryings_0 _S3 = vout_0;
    gl_Position = vout_0.clip_0;
    pass_pos = _S3.pass_pos_0;
    pass_uv = _S3.pass_uv_0;
    return;
}

