// made from fxaa.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D screen_color;

struct Targets_0
{
    vec4 fragColor_0;
};

Targets_0 Targets_x24init_0(vec4 fragColor_1)
{
    Targets_0 _S1;
    _S1.fragColor_0 = fragColor_1;
    return _S1;
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_uv;

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    ivec2 _S2 = (textureSize((screen_color), 0));
    vec2 invVP_0 = 1.0 / vec2(_S2);
    vec3 rgbM_0 = (texture((screen_color), (pass_uv))).xyz;
    float lumaM_0 = dot(rgbM_0, vec3(0.29899999499320984, 0.58700001239776611, 0.11400000005960464));
    float lumaNW_0 = dot((texture((screen_color), (pass_uv + vec2(-1.0, -1.0) * invVP_0))).xyz, vec3(0.29899999499320984, 0.58700001239776611, 0.11400000005960464));
    float lumaNE_0 = dot((texture((screen_color), (pass_uv + vec2(1.0, -1.0) * invVP_0))).xyz, vec3(0.29899999499320984, 0.58700001239776611, 0.11400000005960464));
    float lumaSW_0 = dot((texture((screen_color), (pass_uv + vec2(-1.0, 1.0) * invVP_0))).xyz, vec3(0.29899999499320984, 0.58700001239776611, 0.11400000005960464));
    float lumaSE_0 = dot((texture((screen_color), (pass_uv + invVP_0))).xyz, vec3(0.29899999499320984, 0.58700001239776611, 0.11400000005960464));
    float _S3 = min(lumaM_0, min(min(lumaNW_0, lumaNE_0), min(lumaSW_0, lumaSE_0)));
    float _S4 = max(lumaM_0, max(max(lumaNW_0, lumaNE_0), max(lumaSW_0, lumaSE_0)));
    if((_S4 - _S3) < (max(0.0625, _S4 * 0.125)))
    {
        pout_0.fragColor_0 = vec4(rgbM_0, 1.0);
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    vec2 dir_0;
    float _S5 = lumaNW_0 + lumaNE_0;
    dir_0[0] = - (_S5 - (lumaSW_0 + lumaSE_0));
    dir_0[1] = lumaNW_0 + lumaSW_0 - (lumaNE_0 + lumaSE_0);
    vec2 _S6 = clamp(dir_0 * (1.0 / (min(abs(dir_0.x), abs(dir_0.y)) + max((_S5 + lumaSW_0 + lumaSE_0) * 0.25 * 0.125, 0.0078125))), vec2(-8.0), vec2(8.0)) * invVP_0;
    dir_0 = _S6;
    vec3 rgbA_0 = 0.5 * ((texture((screen_color), (pass_uv + _S6 * -0.1666666567325592))).xyz + (texture((screen_color), (pass_uv + _S6 * 0.16666668653488159))).xyz);
    vec3 rgbB_0 = rgbA_0 * 0.5 + 0.25 * ((texture((screen_color), (pass_uv + _S6 * -0.5))).xyz + (texture((screen_color), (pass_uv + _S6 * 0.5))).xyz);
    float lumaB_0 = dot(rgbB_0, vec3(0.29899999499320984, 0.58700001239776611, 0.11400000005960464));
    bool _S7;
    if(lumaB_0 < _S3)
    {
        _S7 = true;
    }
    else
    {
        _S7 = lumaB_0 > _S4;
    }
    vec3 outRGB_0;
    if(_S7)
    {
        outRGB_0 = rgbA_0;
    }
    else
    {
        outRGB_0 = rgbB_0;
    }
    pout_0.fragColor_0 = vec4(outRGB_0, 1.0);
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

