// made from textured_frames.frag.slang by shader_tool, change that one
// knows: MATERIAL_PREVIEW_PASS
uniform sampler2DArray texture_sampler;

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

layout(location = 0) out vec4 entryPointParam_main_fragDiffColor_0;

layout(location = 1) out vec4 entryPointParam_main_fragPosition_0;

layout(location = 2) out vec4 entryPointParam_main_fragNormal_0;

layout(location = 3) out vec4 entryPointParam_main_fragEmission_0;

in vec3 pass_world_pos;

in vec3 pass_world_normal;

in vec2 pass_tex_coord;

void main()
{
    const vec4 _S2 = vec4(0.0);
    SurfaceTargets_0 pout_0 = SurfaceTargets_x24init_0(_S2, _S2, _S2, _S2);
    pout_0.fragDiffColor_0 = vec4((texture((texture_sampler), (vec3(pass_tex_coord, 1.0)))).xyz.xyz, 1.0);
    pout_0.fragPosition_0 = vec4(pass_world_pos, 1.0);
    pout_0.fragNormal_0 = vec4(pass_world_normal, 1.0);
    pout_0.fragEmission_0 = vec4(0.0, 0.0, 0.0, 1.0);
    SurfaceTargets_0 _S3 = pout_0;
    entryPointParam_main_fragDiffColor_0 = pout_0.fragDiffColor_0;
    entryPointParam_main_fragPosition_0 = _S3.fragPosition_0;
    entryPointParam_main_fragNormal_0 = _S3.fragNormal_0;
    entryPointParam_main_fragEmission_0 = _S3.fragEmission_0;
    return;
}

