// made from particle.vert.slang by shader_tool, change that one
// knows:
uniform sampler2D uPosLife;

uniform sampler2D uVelRot;

uniform sampler2D uExtra;

uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
uniform mat4x4 camface_trans;
uniform int texWidth;
struct ParticleVaryings_0
{
    vec4 clip_0;
    vec3 pass_wpos_0;
    vec2 pass_uv_0;
    float pass_life_0;
    int pass_tex_0;
};

ParticleVaryings_0 ParticleVaryings_x24init_0(vec4 clip_1, vec3 pass_wpos_1, vec2 pass_uv_1, float pass_life_1, int pass_tex_1)
{
    ParticleVaryings_0 _S1;
    _S1.clip_0 = clip_1;
    _S1.pass_wpos_0 = pass_wpos_1;
    _S1.pass_uv_0 = pass_uv_1;
    _S1.pass_life_0 = pass_life_1;
    _S1.pass_tex_0 = pass_tex_1;
    return _S1;
}

out vec3 pass_wpos;

out vec2 pass_uv;

out float pass_life;

flat out int pass_tex;

layout(location = 0) in vec3 pos;

void main()
{
    const vec3 _S2 = vec3(0.0);
    const vec2 _S3 = vec2(0.0);
    ParticleVaryings_0 vout_0 = ParticleVaryings_x24init_0(vec4(0.0), _S2, _S3, 0.0, 0);
    int id_0 = int(uint(gl_InstanceID));
    int _S4 = max(texWidth, 1);
    int _S5 = id_0 % _S4;
    int _S6 = id_0 / _S4;
    ivec3 _S7 = ivec3(ivec2(_S5, _S6), 0);
    vec4 pl_0 = (texelFetch((uPosLife), ((_S7)).xy, ((_S7)).z));
    vec4 vr_0 = (texelFetch((uVelRot), ((_S7)).xy, ((_S7)).z));
    vec4 ex_0 = (texelFetch((uExtra), ((_S7)).xy, ((_S7)).z));
    float _S8 = pl_0.w;
    if(_S8 <= 0.0)
    {
        vout_0.pass_wpos_0 = _S2;
        vout_0.pass_uv_0 = _S3;
        vout_0.pass_life_0 = 0.0;
        vout_0.pass_tex_0 = 0;
        vout_0.clip_0 = vec4(2.0, 2.0, 2.0, 1.0);
        ParticleVaryings_0 _S9 = vout_0;
        gl_Position = vout_0.clip_0;
        pass_wpos = _S9.pass_wpos_0;
        pass_uv = _S9.pass_uv_0;
        pass_life = _S9.pass_life_0;
        pass_tex = _S9.pass_tex_0;
        return;
    }
    float rot_0 = vr_0.w;
    float c_0 = cos(rot_0);
    float s_0 = sin(rot_0);
    float _S10 = pos.x * max(ex_0.y, 0.0099999997764825821);
    float _S11 = pos.y * max(ex_0.z, 0.0099999997764825821);
    vec3 pass_pos_nc_0 = (((camface_trans) * (vec4(_S10 * c_0 - _S11 * s_0, _S10 * s_0 + _S11 * c_0, 0.0, 1.0)))).xyz + pl_0.xyz;
    vout_0.pass_wpos_0 = pass_pos_nc_0;
    vout_0.pass_uv_0 = vec2(pos.x / 2.0 + 0.5, pos.y / 2.0 + 0.5);
    vout_0.pass_life_0 = _S8;
    vout_0.pass_tex_0 = int(ex_0.w + 0.5);
    vout_0.clip_0 = (((projectionMatrix) * ((((viewMatrix) * (vec4(pass_pos_nc_0, 1.0)))))));
    ParticleVaryings_0 _S12 = vout_0;
    gl_Position = vout_0.clip_0;
    pass_wpos = _S12.pass_wpos_0;
    pass_uv = _S12.pass_uv_0;
    pass_life = _S12.pass_life_0;
    pass_tex = _S12.pass_tex_0;
    return;
}

