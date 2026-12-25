// made from mesh_skinned_depth.vert.slang by shader_tool, change that one
// knows: GPU_SKIN_PALETTE_INSTANCED GPU_SKIN_TEXTURE IS_INSTANCED
uniform vec2 retro_grid;
uniform mat4x4  jointTransforms[64];
uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
uniform vec3 tr_pos;
uniform mat3x3 tr_scl;
uniform vec4 tr_rot;
uniform vec4 params;
mat4x4 fetch_joint_transform_0(int joint_idx_0)
{
    return jointTransforms[joint_idx_0];
}

vec4 skin_vector_0(vec4 vec_0, vec3 joint_indices_0, vec3 joint_weights_0)
{
    const vec4 skin_vec_0 = vec4(0.0);
    float _S1 = joint_indices_0.x;
    vec4 skin_vec_1;
    if(_S1 != -1.0)
    {
        skin_vec_1 = joint_weights_0.x * (((fetch_joint_transform_0(int(_S1))) * (vec_0)));
    }
    else
    {
        skin_vec_1 = skin_vec_0;
    }
    float _S2 = joint_indices_0.y;
    if(_S2 != -1.0)
    {
        skin_vec_1 = skin_vec_1 + joint_weights_0.y * (((fetch_joint_transform_0(int(_S2))) * (vec_0)));
    }
    else
    {
    }
    float _S3 = joint_indices_0.z;
    if(_S3 != -1.0)
    {
        skin_vec_1 = skin_vec_1 + joint_weights_0.z * (((fetch_joint_transform_0(int(_S3))) * (vec_0)));
    }
    else
    {
    }
    return skin_vec_1;
}

struct Placement_0
{
    vec3 pos_0;
    mat3x3 scl_0;
    vec4 rot_0;
};

struct VertexIn_0
{
    vec3 pos_1;
    vec3 jointIndices_0;
    vec3 jointWeights_0;
};

Placement_0 placement_0(VertexIn_0 vin_0)
{
    Placement_0 at_0;
    at_0.pos_0 = tr_pos;
    at_0.scl_0 = tr_scl;
    at_0.rot_0 = tr_rot;
    return at_0;
}

vec3 quatMultVec3_0(vec3 v_0, vec4 quattt_0)
{
    vec3 _S4 = quattt_0.xyz;
    return v_0 + cross(_S4, cross(_S4, v_0) + v_0 * quattt_0.w) * 2.0;
}

vec4 place_0(vec4 pos_2, Placement_0 at_1)
{
    vec4 _S5 = pos_2;
    _S5.xyz = (((pos_2.xyz) * (at_1.scl_0)));
    _S5.xyz = quatMultVec3_0(_S5.xyz, at_1.rot_0);
    _S5.xyz = _S5.xyz + at_1.pos_0;
    return _S5;
}

layout(location = 0) in vec3 pos;

layout(location = 4) in vec3 jointIndices;

layout(location = 5) in vec3 jointWeights;

struct DepthVaryings_0
{
    vec4 clip_0;
};

void main()
{
    VertexIn_0 _S6 = VertexIn_0(pos, jointIndices, jointWeights);
    vec4 pos_3 = place_0(skin_vector_0(vec4(pos, 1.0), jointIndices, jointWeights), placement_0(_S6));
    DepthVaryings_0 vout_0;
    vout_0.clip_0 = (((projectionMatrix) * ((((viewMatrix) * (vec4(pos_3.xyz / pos_3.w, 1.0)))))));
    gl_Position = vout_0.clip_0;
    return;
}

