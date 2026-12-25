// made from mesh_skinned.vert.slang by shader_tool, change that one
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

void skin_vectors_0(vec4 pos_vec_0, vec4 normal_vec_0, vec3 joint_indices_0, vec3 joint_weights_0, out vec4 skin_pos_0, out vec4 skin_normal_0)
{
    skin_pos_0 = vec4(0.0);
    const vec3 skin_norm_0 = vec3(0.0);
    vec3 norm_dir_0 = normal_vec_0.xyz;
    float _S1 = joint_indices_0.x;
    vec3 skin_norm_1;
    if(_S1 != -1.0)
    {
        mat4x4 jm_0 = fetch_joint_transform_0(int(_S1));
        float _S2 = joint_weights_0.x;
        skin_pos_0 = skin_pos_0 + _S2 * (((jm_0) * (pos_vec_0)));
        skin_norm_1 = _S2 * (((jm_0) * (vec4(norm_dir_0, 0.0)))).xyz;
    }
    else
    {
        skin_norm_1 = skin_norm_0;
    }
    float _S3 = joint_indices_0.y;
    if(_S3 != -1.0)
    {
        mat4x4 jm_1 = fetch_joint_transform_0(int(_S3));
        float _S4 = joint_weights_0.y;
        skin_pos_0 = skin_pos_0 + _S4 * (((jm_1) * (pos_vec_0)));
        skin_norm_1 = skin_norm_1 + _S4 * (((jm_1) * (vec4(norm_dir_0, 0.0)))).xyz;
    }
    float _S5 = joint_indices_0.z;
    if(_S5 != -1.0)
    {
        mat4x4 jm_2 = fetch_joint_transform_0(int(_S5));
        float _S6 = joint_weights_0.z;
        skin_pos_0 = skin_pos_0 + _S6 * (((jm_2) * (pos_vec_0)));
        skin_norm_1 = skin_norm_1 + _S6 * (((jm_2) * (vec4(norm_dir_0, 0.0)))).xyz;
    }
    skin_normal_0 = vec4(skin_norm_1, 0.0);
    return;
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
    vec2 texCoord_0;
    vec3 normal_0;
    vec3 tangent_0;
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
    vec3 _S7 = quattt_0.xyz;
    return v_0 + cross(_S7, cross(_S7, v_0) + v_0 * quattt_0.w) * 2.0;
}

vec4 place_0(vec4 pos_2, Placement_0 at_1)
{
    vec4 _S8 = pos_2;
    _S8.xyz = (((pos_2.xyz) * (at_1.scl_0)));
    _S8.xyz = quatMultVec3_0(_S8.xyz, at_1.rot_0);
    _S8.xyz = _S8.xyz + at_1.pos_0;
    return _S8;
}

struct MeshVaryings_0
{
    vec4 clip_0;
    vec3 pass_world_pos_0;
    vec3 pass_screen_pos_0;
    vec3 pass_world_normal_0;
    vec3 pass_world_tangent_0;
    vec3 pass_world_bitangent_0;
    vec2 pass_tex_coord_0;
};

MeshVaryings_0 mesh_vertex_0(vec4 pos_3, vec4 normal_1, vec3 tangent_1, vec2 tex_coord_0, Placement_0 at_2, mat4x4 view_0, mat4x4 projection_0)
{
    vec4 wpos_0 = place_0(pos_3, at_2);
    vec3 wnorm_0 = quatMultVec3_0(normal_1.xyz, at_2.rot_0);
    vec3 wtang_0 = quatMultVec3_0(tangent_1, at_2.rot_0);
    MeshVaryings_0 vout_0;
    vec3 _S9 = wpos_0.xyz / wpos_0.w;
    vout_0.pass_world_pos_0 = _S9;
    vec3 _S10 = normalize(wnorm_0 / normal_1.w);
    vout_0.pass_world_normal_0 = _S10;
    vout_0.pass_world_tangent_0 = wtang_0;
    vout_0.pass_world_bitangent_0 = cross(_S10, wtang_0);
    vout_0.pass_tex_coord_0 = tex_coord_0;
    vec4 _S11 = vec4(_S9, 1.0);
    vec4 seen_0 = (((view_0) * (_S11)));
    vout_0.pass_screen_pos_0 = seen_0.xyz / seen_0.w;
    vout_0.clip_0 = ((((((projection_0) * (view_0)))) * (_S11)));
    bool _S12;
    if((retro_grid.x) > 0.5)
    {
        _S12 = (vout_0.clip_0.w) > 1.5;
    }
    else
    {
        _S12 = false;
    }
    if(_S12)
    {
        vout_0.clip_0 = vec4(floor(vout_0.clip_0.xy / vout_0.clip_0.w * retro_grid + 0.5) / retro_grid, vout_0.clip_0.z / vout_0.clip_0.w, 1.0);
    }
    return vout_0;
}

out vec3 pass_world_pos;

out vec3 pass_screen_pos;

out vec3 pass_world_normal;

out vec3 pass_world_tangent;

out vec3 pass_world_bitangent;

out vec2 pass_tex_coord;

layout(location = 0) in vec3 pos;

layout(location = 1) in vec2 texCoord;

layout(location = 2) in vec3 normal;

layout(location = 3) in vec3 tangent;

layout(location = 4) in vec3 jointIndices;

layout(location = 5) in vec3 jointWeights;

void main()
{
    vec4 pos_4;
    vec4 normal_2;
    skin_vectors_0(vec4(pos, 1.0), vec4(normal, 1.0), jointIndices, jointWeights, pos_4, normal_2);
    VertexIn_0 _S13 = VertexIn_0(pos, texCoord, normal, tangent, jointIndices, jointWeights);
    MeshVaryings_0 _S14 = mesh_vertex_0(pos_4, vec4(normalize(normal_2.xyz), 1.0), tangent, texCoord, placement_0(_S13), viewMatrix, projectionMatrix);
    gl_Position = _S14.clip_0;
    pass_world_pos = _S14.pass_world_pos_0;
    pass_screen_pos = _S14.pass_screen_pos_0;
    pass_world_normal = _S14.pass_world_normal_0;
    pass_world_tangent = _S14.pass_world_tangent_0;
    pass_world_bitangent = _S14.pass_world_bitangent_0;
    pass_tex_coord = _S14.pass_tex_coord_0;
    return;
}

