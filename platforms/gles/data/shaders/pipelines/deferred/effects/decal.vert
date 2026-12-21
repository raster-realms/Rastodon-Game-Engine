// made from decal.vert.slang by shader_tool, change that one
// knows:
uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
uniform vec3 tr_pos;
uniform vec4 tr_rot;
uniform mat3x3 tr_scl;
struct Varyings_0
{
    vec4 clip_0;
};

Varyings_0 Varyings_x24init_0(vec4 clip_1)
{
    Varyings_0 _S1;
    _S1.clip_0 = clip_1;
    return _S1;
}

vec3 quat_mult_vec3_0(vec3 v_0, vec4 q_0)
{
    vec3 _S2 = q_0.xyz;
    return v_0 + 2.0 * cross(_S2, cross(_S2, v_0) + q_0.w * v_0);
}

layout(location = 0) in vec3 pos;

void main()
{
    Varyings_0 vout_0 = Varyings_x24init_0(vec4(0.0));
    vout_0.clip_0 = (((projectionMatrix) * ((((viewMatrix) * (vec4(quat_mult_vec3_0((((tr_scl) * (pos))), tr_rot) + tr_pos, 1.0)))))));
    gl_Position = vout_0.clip_0;
    return;
}

