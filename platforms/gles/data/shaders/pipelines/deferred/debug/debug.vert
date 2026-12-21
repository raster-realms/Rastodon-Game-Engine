// made from debug.vert.slang by shader_tool, change that one
// knows:
uniform vec3 tr_pos;
uniform mat3x3 tr_scl;
uniform vec4 tr_rot;
uniform vec4 clip_vec;
uniform vec4 params;
uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
mat4x4 mat4_identity_0()
{
    return mat4x4(vec4(1.0, 0.0, 0.0, 0.0), vec4(0.0, 1.0, 0.0, 0.0), vec4(0.0, 0.0, 1.0, 0.0), vec4(0.0, 0.0, 0.0, 1.0));
}

void mat4_setRot_0(inout mat4x4 matrix_0, float qx_0, float qy_0, float qz_0, float qw_0)
{
    float sx_0 = qx_0 * qx_0;
    float sy_0 = qy_0 * qy_0;
    float sz_0 = qz_0 * qz_0;
    float sw_0 = qw_0 * qw_0;
    float inv_0 = 1.0 / (sx_0 + sy_0 + sz_0 + sw_0);
    matrix_0[0][0] = (sx_0 - sy_0 - sz_0 + sw_0) * inv_0;
    float _S1 = - sx_0;
    matrix_0[1][1] = (_S1 + sy_0 - sz_0 + sw_0) * inv_0;
    matrix_0[2][2] = (_S1 - sy_0 + sz_0 + sw_0) * inv_0;
    float inv_1 = inv_0 * 2.0;
    float t1_0 = qx_0 * qy_0;
    float t2_0 = qz_0 * qw_0;
    matrix_0[0][1] = (t1_0 + t2_0) * inv_1;
    matrix_0[1][0] = (t1_0 - t2_0) * inv_1;
    float t1_1 = qx_0 * qz_0;
    float t2_1 = qy_0 * qw_0;
    matrix_0[0][2] = (t1_1 - t2_1) * inv_1;
    matrix_0[2][0] = (t1_1 + t2_1) * inv_1;
    float t1_2 = qy_0 * qz_0;
    float t2_2 = qx_0 * qw_0;
    matrix_0[1][2] = (t1_2 + t2_2) * inv_1;
    matrix_0[2][1] = (t1_2 - t2_2) * inv_1;
    return;
}

void mat4_scale_0(inout mat4x4 matrix_1, mat3x3 factor_0)
{
    mat4x4 m_0 = mat4_identity_0();
    m_0[0][0] = factor_0[0][0];
    m_0[0][1] = factor_0[0][1];
    m_0[0][2] = factor_0[0][2];
    m_0[1][0] = factor_0[1][0];
    m_0[1][1] = factor_0[1][1];
    m_0[1][2] = factor_0[1][2];
    m_0[2][0] = factor_0[2][0];
    m_0[2][1] = factor_0[2][1];
    m_0[2][2] = factor_0[2][2];
    matrix_1 = (((matrix_1) * (m_0)));
    return;
}

void mat4_setPos_0(inout mat4x4 matrix_2, vec3 pos_0)
{
    matrix_2[3] = vec4(pos_0.x, pos_0.y, pos_0.z, matrix_2[3][3]);
    return;
}

void constr_transform_0(inout mat4x4 transform_0, vec3 pos_1, vec4 rot_0, mat3x3 scal_0)
{
    transform_0 = mat4_identity_0();
    mat4_setRot_0(transform_0, rot_0[0], rot_0[1], rot_0[2], rot_0[3]);
    mat4_scale_0(transform_0, scal_0);
    mat4_setPos_0(transform_0, pos_1);
    return;
}

out vec3 pass_world_pos;

layout(location = 0) in vec3 pos;

layout(location = 1) in float transassoc;

struct DebugVaryings_0
{
    vec4 clip_0;
    vec3 pass_world_pos_0;
};

void main()
{
    mat4x4 transform_1 = mat4_identity_0();
    constr_transform_0(transform_1, tr_pos, tr_rot, tr_scl);
    vec4 at_0 = vec4(pos, 1.0);
    vec4 at_1;
    if(transassoc > -0.5)
    {
        if(int(transassoc) == 0)
        {
            at_1 = clip_vec;
        }
        else
        {
            at_1 = params;
        }
        at_1 = (vec4(at_1.xyz, 0.0) + at_0) * at_1.w;
    }
    else
    {
        at_1 = at_0;
    }
    vec4 at_2 = (((transform_1) * (at_1)));
    DebugVaryings_0 vout_0;
    vec3 _S2 = (at_2 / at_2.w).xyz;
    vout_0.pass_world_pos_0 = _S2;
    vout_0.clip_0 = ((((((projectionMatrix) * (viewMatrix)))) * (vec4(_S2, 1.0))));
    DebugVaryings_0 _S3 = vout_0;
    gl_Position = vout_0.clip_0;
    pass_world_pos = _S3.pass_world_pos_0;
    return;
}

