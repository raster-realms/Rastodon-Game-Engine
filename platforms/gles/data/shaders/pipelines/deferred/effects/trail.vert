// made from trail.vert.slang by shader_tool, change that one
// knows:
uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
uniform vec2 viewport;
uniform mat4x4  transforms[8];
uniform float total_p;
uniform float width;
struct TrailVaryings_0
{
    vec4 clip_0;
    float pass_advancec_0;
    vec3 pass_wpos_0;
};

TrailVaryings_0 TrailVaryings_x24init_0(vec4 clip_1, float pass_advancec_1, vec3 pass_wpos_1)
{
    TrailVaryings_0 _S1;
    _S1.clip_0 = clip_1;
    _S1.pass_advancec_0 = pass_advancec_1;
    _S1.pass_wpos_0 = pass_wpos_1;
    return _S1;
}

vec4 transform_0(vec3 coord_0)
{
    return (((projectionMatrix) * ((((viewMatrix) * (vec4(coord_0, 1.0)))))));
}

vec2 project_0(vec4 device_0)
{
    return (device_0.xyz / device_0.w * 0.5 + 0.5).xy * viewport;
}

vec4 unproject_0(vec2 screen_0, float z_0, float w_0)
{
    return vec4((screen_0 / viewport * 2.0 - 1.0) * w_0, z_0, w_0);
}

out float pass_advancec;

out vec3 pass_wpos;

layout(location = 0) in float bcentr;

layout(location = 1) in float transassoc;

void main()
{
    vec2 _S2;
    mat4x4 _S3;
    TrailVaryings_0 vout_0 = TrailVaryings_x24init_0(vec4(0.0), 0.0, vec3(0.0));
    if(transassoc > -1.0)
    {
        int _S4 = int(transassoc);
        _S3 = transforms[_S4];
        mat4x4 view_no_trans_0 = viewMatrix;
        view_no_trans_0[3][2] = 0.0;
        view_no_trans_0[3][1] = 0.0;
        view_no_trans_0[3][0] = 0.0;
        _S2 = normalize((((projectionMatrix) * ((((view_no_trans_0) * (vec4(transforms[_S4][0][0], transforms[_S4][0][1], transforms[_S4][0][2], 1.0))))))).xy) * bcentr;
    }
    else
    {
        vout_0.clip_0 = vec4(0.0, 0.0, 0.0, 0.0);
        vout_0.pass_wpos_0 = vec3(0.0, 0.0, 0.0);
        TrailVaryings_0 _S5 = vout_0;
        gl_Position = vout_0.clip_0;
        pass_advancec = _S5.pass_advancec_0;
        pass_wpos = _S5.pass_wpos_0;
        return;
    }
    vec3 _S6 = vec3(_S3[3][0], _S3[3][1], _S3[3][2]);
    vec4 dCurrent_0 = transform_0(_S6);
    float _S7 = dCurrent_0.z;
    vec2 pos_0 = project_0(dCurrent_0) + _S2 * width / _S7;
    vout_0.pass_advancec_0 = transassoc / total_p;
    vout_0.pass_wpos_0 = _S6;
    vout_0.clip_0 = unproject_0(pos_0, _S7, dCurrent_0.w);
    TrailVaryings_0 _S8 = vout_0;
    gl_Position = vout_0.clip_0;
    pass_advancec = _S8.pass_advancec_0;
    pass_wpos = _S8.pass_wpos_0;
    return;
}

