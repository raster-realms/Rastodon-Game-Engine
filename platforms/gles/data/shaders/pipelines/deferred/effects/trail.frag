// made from trail.frag.slang by shader_tool, change that one
// knows:
uniform vec3 line_color;
uniform float t_end;
uniform float t_alpha;
struct Targets_0
{
    vec4 fragDiffColor_0;
    vec4 fragPosition_0;
    vec4 fragNormal_0;
    vec4 fragEmission_0;
};

Targets_0 Targets_x24init_0(vec4 fragDiffColor_1, vec4 fragPosition_1, vec4 fragNormal_1, vec4 fragEmission_1)
{
    Targets_0 _S1;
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

in float pass_advancec;

in vec3 pass_wpos;

void main()
{
    const vec4 _S2 = vec4(0.0);
    Targets_0 pout_0 = Targets_x24init_0(_S2, _S2, _S2, _S2);
    vec4 diffuseColour_0 = vec4(line_color, 1.0);
    diffuseColour_0[3] = clamp(3.0 * min(max(t_alpha + 0.30000001192092896 - (1.0 - pass_advancec), 0.0), max(t_end - pass_advancec, 0.0)), 0.0, 1.0);
    pout_0.fragDiffColor_0 = diffuseColour_0;
    pout_0.fragPosition_0 = vec4(pass_wpos, 1.0);
    pout_0.fragNormal_0 = vec4(0.0, 0.0, 1.0, 1.0);
    pout_0.fragEmission_0 = vec4(0.5, 0.5, 0.5, 1.0);
    Targets_0 _S3 = pout_0;
    entryPointParam_main_fragDiffColor_0 = pout_0.fragDiffColor_0;
    entryPointParam_main_fragPosition_0 = _S3.fragPosition_0;
    entryPointParam_main_fragNormal_0 = _S3.fragNormal_0;
    entryPointParam_main_fragEmission_0 = _S3.fragEmission_0;
    return;
}

