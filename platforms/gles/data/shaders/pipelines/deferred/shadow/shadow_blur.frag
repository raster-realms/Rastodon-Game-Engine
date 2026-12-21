// made from shadow_blur.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D screen_depth;

uniform sampler2D tex_edge;

uniform sampler2D screen_normal;

uniform sampler2D screen_position;

uniform sampler2D tex;

uniform mat4x4 viewMatrix;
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

float shadow_edge_factor_0(vec2 uv_0, float centerS_0)
{
    ivec2 _S2 = (textureSize((tex_edge), 0));
    vec2 px_0 = 1.0 / vec2(_S2);
    vec2 _S3 = vec2(px_0.x, 0.0);
    vec2 _S4 = vec2(0.0, px_0.y);
    return clamp((abs((texture((tex_edge), (uv_0 + _S3))).x - centerS_0) + abs((texture((tex_edge), (uv_0 - _S3))).x - centerS_0) + abs((texture((tex_edge), (uv_0 + _S4))).x - centerS_0) + abs((texture((tex_edge), (uv_0 - _S4))).x - centerS_0)) * 12.0, 0.0, 1.0);
}

float fetch_view_z_0(vec2 uv_1)
{
    return max(- (((viewMatrix) * (vec4((texture((screen_position), (uv_1))).xyz, 1.0)))).z, 0.0010000000474974513);
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_pos;

in vec2 pass_uv;

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    if(((texture((screen_depth), (pass_uv))).x) >= 0.99989998340606689)
    {
        pout_0.fragColor_0 = vec4(0.0, 0.0, 0.0, 1.0);
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    float centerHard_0 = (texture((tex_edge), (pass_uv))).x;
    float edge_0 = shadow_edge_factor_0(pass_uv, centerHard_0);
    bool _S5;
    if(edge_0 < 0.05000000074505806)
    {
        if(centerHard_0 <= 0.0010000000474974513)
        {
            _S5 = true;
        }
        else
        {
            _S5 = centerHard_0 >= 0.99900001287460327;
        }
    }
    else
    {
        _S5 = false;
    }
    if(_S5)
    {
        pout_0.fragColor_0 = vec4(centerHard_0, 0.0, 0.0, 1.0);
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    vec3 _S6 = normalize((texture((screen_normal), (pass_uv))).xyz);
    float _S7 = fetch_view_z_0(pass_uv);
    float centerS_1 = (texture((tex), (pass_uv))).x;
    vec2 _S8 = 0.5 * (vec2(1.0) + pass_pos);
    float xs_0;
    if((axis) == 0)
    {
        ivec2 _S9 = (textureSize((tex), 0));
        xs_0 = float(_S9.x);
    }
    else
    {
        ivec2 _S10 = (textureSize((tex), 0));
        xs_0 = float(_S10.y);
    }
    float _S11 = 1.0 / xs_0;
    float i_0 = -3.0;
    float sSum_0 = centerS_1;
    float wSum_0 = 1.0;
    for(;;)
    {
        if(i_0 <= 3.0)
        {
        }
        else
        {
            break;
        }
        if(i_0 == 0.0)
        {
            i_0 = i_0 + 1.0;
            continue;
        }
        vec2 offset_0;
        if((axis) == 0)
        {
            offset_0 = vec2(i_0 * _S11, 0.0);
        }
        else
        {
            offset_0 = vec2(0.0, i_0 * _S11);
        }
        vec2 sUV_0 = _S8 + offset_0;
        float _S12 = sUV_0.x;
        if(_S12 < 0.0)
        {
            _S5 = true;
        }
        else
        {
            _S5 = _S12 > 1.0;
        }
        bool _S13;
        if(_S5)
        {
            _S13 = true;
        }
        else
        {
            _S13 = (sUV_0.y) < 0.0;
        }
        bool _S14;
        if(_S13)
        {
            _S14 = true;
        }
        else
        {
            _S14 = (sUV_0.y) > 1.0;
        }
        if(_S14)
        {
            i_0 = i_0 + 1.0;
            continue;
        }
        float _S15 = 1.0 - max(dot(_S6, normalize((texture((screen_normal), (sUV_0))).xyz)), 0.0);
        float dz_0 = fetch_view_z_0(sUV_0) - _S7;
        float w_0 = exp(- (_S15 * _S15) / 0.064800001680850983) * exp(- (dz_0 * dz_0) / 0.028799999505281448) * exp(- (i_0 * i_0) / 2.7000000476837158);
        float wSum_1 = wSum_0 + w_0;
        sSum_0 = sSum_0 + (texture((tex), (sUV_0))).x * w_0;
        wSum_0 = wSum_1;
        i_0 = i_0 + 1.0;
    }
    pout_0.fragColor_0 = vec4(clamp(mix(centerS_1, sSum_0 / wSum_0, max(edge_0, 0.20000000298023224)), 0.0, 1.0), 0.0, 0.0, 1.0);
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

