// made from surface.frag.slang by shader_tool, change that one
// knows: MATERIAL_PREVIEW_PASS SURFACE_MODEL_M3D
uniform sampler2D texture0;

uniform vec4 Kd;
uniform vec3 campos;
uniform float t;
uniform float dt;
struct SurfaceTargets_0
{
    vec4 fragDiffColor_0;
    vec4 fragPosition_0;
    vec4 fragNormal_0;
    vec4 fragEmission_0;
};

SurfaceTargets_0 SurfaceTargets_x24init_0(vec4 fragDiffColor_1, vec4 fragPosition_1, vec4 fragNormal_1, vec4 fragEmission_1)
{
    SurfaceTargets_0 _S1;
    _S1.fragDiffColor_0 = fragDiffColor_1;
    _S1.fragPosition_0 = fragPosition_1;
    _S1.fragNormal_0 = fragNormal_1;
    _S1.fragEmission_0 = fragEmission_1;
    return _S1;
}

vec3 surface_sample_albedo_0(vec2 pass_tex_coord_0)
{
    return (texture((texture0), (pass_tex_coord_0))).xyz * Kd.xyz;
}

struct MeshVaryings_0
{
    vec4 clip_0;
    vec3 pass_world_pos_0;
    vec3 pass_screen_pos_0;
    vec3 pass_world_normal_0;
    vec3 pass_world_tangent_0;
    vec3 pass_world_bitangent_0;
    vec2 pass_tex_coord_1;
};

SurfaceTargets_0 surface_out_0(MeshVaryings_0 pin_0, vec3 colour_0)
{
    const vec4 _S2 = vec4(0.0);
    SurfaceTargets_0 pout_0 = SurfaceTargets_x24init_0(_S2, _S2, _S2, _S2);
    pout_0.fragDiffColor_0 = vec4(colour_0, 1.0);
    pout_0.fragPosition_0 = vec4(pin_0.pass_world_pos_0, 1.0);
    pout_0.fragNormal_0 = vec4(pin_0.pass_world_normal_0, 1.0);
    pout_0.fragEmission_0 = vec4(vec3(0.20000000298023224), 1.0);
    return pout_0;
}

layout(location = 0) out vec4 entryPointParam_main_fragDiffColor_0;

layout(location = 1) out vec4 entryPointParam_main_fragPosition_0;

layout(location = 2) out vec4 entryPointParam_main_fragNormal_0;

layout(location = 3) out vec4 entryPointParam_main_fragEmission_0;

in vec3 pass_world_pos;

in vec3 pass_screen_pos;

in vec3 pass_world_normal;

in vec3 pass_world_tangent;

in vec3 pass_world_bitangent;

in vec2 pass_tex_coord;

void main()
{
    MeshVaryings_0 _S3 = MeshVaryings_0(gl_FragCoord, pass_world_pos, pass_screen_pos, pass_world_normal, pass_world_tangent, pass_world_bitangent, pass_tex_coord);
    SurfaceTargets_0 pout_1 = surface_out_0(_S3, surface_sample_albedo_0(pass_tex_coord));
    entryPointParam_main_fragDiffColor_0 = pout_1.fragDiffColor_0;
    entryPointParam_main_fragPosition_0 = pout_1.fragPosition_0;
    entryPointParam_main_fragNormal_0 = pout_1.fragNormal_0;
    entryPointParam_main_fragEmission_0 = pout_1.fragEmission_0;
    return;
}

