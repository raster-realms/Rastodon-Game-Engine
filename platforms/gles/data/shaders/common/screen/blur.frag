// made from blur.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D tex;

uniform int axis;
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

vec3 extractBright_0(vec3 c_0)
{
    float soft_0 = clamp(max(max(c_0.x, c_0.y), c_0.z) - 0.31999999284744263 + 0.31999999284744263, 0.0, 0.63999998569488525);
    return c_0 * (soft_0 * soft_0 / max(1.2799999713897705, 9.9999997473787516e-06));
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_uv;

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    ivec2 _S2 = (textureSize((tex), 0));
    vec2 _S3 = 1.0 / vec2(_S2);
    int ri_0 = int(ceil(5.0));
    const vec3 _S4 = vec3(0.0);
    int i_0 = - ri_0;
    vec3 col_0 = _S4;
    float wSum_0 = 0.0;
    for(;;)
    {
        if(i_0 <= ri_0)
        {
        }
        else
        {
            break;
        }
        float x_0 = float(i_0);
        float w_0 = exp(- (x_0 * x_0) / 50.0);
        vec2 offset_0;
        if((axis) == 0)
        {
            offset_0 = vec2(x_0 * _S3.x, 0.0);
        }
        else
        {
            offset_0 = vec2(0.0, x_0 * _S3.y);
        }
        vec3 s_0 = (texture((tex), (pass_uv + offset_0))).xyz;
        vec3 s_1;
        if((axis) == 0)
        {
            s_1 = extractBright_0(s_0);
        }
        else
        {
            s_1 = s_0;
        }
        vec3 col_1 = col_0 + s_1 * w_0;
        float wSum_1 = wSum_0 + w_0;
        i_0 = i_0 + 1;
        col_0 = col_1;
        wSum_0 = wSum_1;
    }
    pout_0.fragColor_0 = vec4(col_0 / max(wSum_0, 9.9999997473787516e-06), 1.0);
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

