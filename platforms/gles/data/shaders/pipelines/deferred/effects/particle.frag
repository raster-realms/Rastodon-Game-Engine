// made from particle.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D uAlbedo1;

uniform sampler2D uAlbedo2;

uniform sampler2D uAlbedo3;

uniform sampler2D uAlbedo4;

uniform sampler2D uAlbedo5;

uniform sampler2D uAlbedo6;

uniform sampler2D uAlbedo7;

uniform sampler2D uAlbedo8;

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

vec4 albedoOf_0(int slot_0, vec2 uv_0)
{
    if(slot_0 == 1)
    {
        return (texture((uAlbedo1), (uv_0)));
    }
    if(slot_0 == 2)
    {
        return (texture((uAlbedo2), (uv_0)));
    }
    if(slot_0 == 3)
    {
        return (texture((uAlbedo3), (uv_0)));
    }
    if(slot_0 == 4)
    {
        return (texture((uAlbedo4), (uv_0)));
    }
    if(slot_0 == 5)
    {
        return (texture((uAlbedo5), (uv_0)));
    }
    if(slot_0 == 6)
    {
        return (texture((uAlbedo6), (uv_0)));
    }
    if(slot_0 == 7)
    {
        return (texture((uAlbedo7), (uv_0)));
    }
    return (texture((uAlbedo8), (uv_0)));
}

layout(location = 0) out vec4 entryPointParam_main_fragDiffColor_0;

layout(location = 1) out vec4 entryPointParam_main_fragPosition_0;

layout(location = 2) out vec4 entryPointParam_main_fragNormal_0;

layout(location = 3) out vec4 entryPointParam_main_fragEmission_0;

in vec3 pass_wpos;

in vec2 pass_uv;

in float pass_life;

flat in int pass_tex;

void main()
{
    const vec4 _S2 = vec4(0.0);
    Targets_0 pout_0 = Targets_x24init_0(_S2, _S2, _S2, _S2);
    if(pass_life <= 0.0)
    {
        discard;
    }
    const vec4 _S3 = vec4(1.0, 1.0, 0.0, 1.0);
    vec4 col_0;
    if(pass_tex > 0)
    {
        col_0 = albedoOf_0(pass_tex, pass_uv);
    }
    else
    {
        vec2 c_0 = pass_uv * 2.0 - 1.0;
        if((dot(c_0, c_0)) > 1.0)
        {
            discard;
        }
        col_0 = _S3;
    }
    if((col_0.w * 0.89999997615814209 * exp(-3.5 * max(1.1000000238418579 - pass_life, 0.0))) <= (fract(52.982917785644531 * fract(dot(gl_FragCoord.xy, vec2(0.067110560834407806, 0.0058371499180793762))))))
    {
        discard;
    }
    pout_0.fragDiffColor_0 = col_0;
    pout_0.fragPosition_0 = vec4(pass_wpos, 0.25);
    pout_0.fragNormal_0 = vec4(0.0, 0.0, 1.0, 1.0);
    pout_0.fragEmission_0 = vec4(0.5, 0.5, 0.5, 1.0);
    Targets_0 _S4 = pout_0;
    entryPointParam_main_fragDiffColor_0 = pout_0.fragDiffColor_0;
    entryPointParam_main_fragPosition_0 = _S4.fragPosition_0;
    entryPointParam_main_fragNormal_0 = _S4.fragNormal_0;
    entryPointParam_main_fragEmission_0 = _S4.fragEmission_0;
    return;
}

