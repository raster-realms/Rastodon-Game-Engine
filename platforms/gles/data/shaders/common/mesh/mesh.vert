// made from mesh.vert.slang by shader_tool, change that one
// knows: IS_INSTANCED
uniform vec2 retro_grid;
uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
uniform vec3 tr_pos;
uniform mat3x3 tr_scl;
uniform vec4 tr_rot;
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
    vec3 _S1 = quattt_0.xyz;
    return v_0 + cross(_S1, cross(_S1, v_0) + v_0 * quattt_0.w) * 2.0;
}

vec4 place_0(vec4 pos_2, Placement_0 at_1)
{
    vec4 _S2 = pos_2;
    _S2.xyz = (((pos_2.xyz) * (at_1.scl_0)));
    _S2.xyz = quatMultVec3_0(_S2.xyz, at_1.rot_0);
    _S2.xyz = _S2.xyz + at_1.pos_0;
    return _S2;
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
    vec3 _S3 = wpos_0.xyz / wpos_0.w;
    vout_0.pass_world_pos_0 = _S3;
    vec3 _S4 = normalize(wnorm_0 / normal_1.w);
    vout_0.pass_world_normal_0 = _S4;
    vout_0.pass_world_tangent_0 = wtang_0;
    vout_0.pass_world_bitangent_0 = cross(_S4, wtang_0);
    vout_0.pass_tex_coord_0 = tex_coord_0;
    vec4 _S5 = vec4(_S3, 1.0);
    vec4 seen_0 = (((view_0) * (_S5)));
    vout_0.pass_screen_pos_0 = seen_0.xyz / seen_0.w;
    vout_0.clip_0 = ((((((projection_0) * (view_0)))) * (_S5)));
    bool _S6;
    if((retro_grid.x) > 0.5)
    {
        _S6 = (vout_0.clip_0.w) > 1.5;
    }
    else
    {
        _S6 = false;
    }
    if(_S6)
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

void main()
{
    VertexIn_0 _S7 = VertexIn_0(pos, texCoord, normal, tangent);
    MeshVaryings_0 _S8 = mesh_vertex_0(vec4(pos, 1.0), vec4(normal, 1.0), tangent, texCoord, placement_0(_S7), viewMatrix, projectionMatrix);
    gl_Position = _S8.clip_0;
    pass_world_pos = _S8.pass_world_pos_0;
    pass_screen_pos = _S8.pass_screen_pos_0;
    pass_world_normal = _S8.pass_world_normal_0;
    pass_world_tangent = _S8.pass_world_tangent_0;
    pass_world_bitangent = _S8.pass_world_bitangent_0;
    pass_tex_coord = _S8.pass_tex_coord_0;
    return;
}

