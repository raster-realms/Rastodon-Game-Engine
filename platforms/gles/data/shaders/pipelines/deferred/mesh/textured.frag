// made from textured.frag.slang by shader_tool, change that one
// knows: MATERIAL_PREVIEW_PASS
uniform sampler2D texture0;

uniform vec3 campos;
uniform float t;
uniform float dt;
uniform float num_lights;
uniform vec3  lightpos[4];
uniform vec3 offset0;
uniform vec3 scale0;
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
    vec2 matScaleFactor_0 = scale0.xy;
    pout_0.fragDiffColor_0 = vec4(vec4((texture((texture0), (pass_tex_coord * matScaleFactor_0 + (vec2(0.5, 0.5) - matScaleFactor_0 * 0.5 + vec2(offset0.x, 1.0 - offset0.y))))).xyz.xyz, 1.0).xyz, 1.0);
    pout_0.fragPosition_0 = vec4(pass_world_pos, 1.0);
    pout_0.fragNormal_0 = vec4(pass_world_normal, 1.0);
    pout_0.fragEmission_0 = vec4(vec3(0.20000000298023224), 1.0);
    SurfaceTargets_0 _S3 = pout_0;
    entryPointParam_main_fragDiffColor_0 = pout_0.fragDiffColor_0;
    entryPointParam_main_fragPosition_0 = _S3.fragPosition_0;
    entryPointParam_main_fragNormal_0 = _S3.fragNormal_0;
    entryPointParam_main_fragEmission_0 = _S3.fragEmission_0;
    return;
}

