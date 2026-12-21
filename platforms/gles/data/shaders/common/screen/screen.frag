// made from screen.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D screen_position;

uniform sampler2D screen_color;

uniform vec4 retro;
uniform vec4 blur;
uniform vec4 front;
uniform vec4 tone_levels;
uniform vec4 tone_colour;
uniform vec4 tone_shadows;
uniform vec4 tone_lights;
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

bool inFront_0(vec2 uv_0)
{
    if((front.w) <= 0.0)
    {
        return false;
    }
    vec3 _S2 = (textureLod((screen_position), (uv_0), (0.0))).xyz;
    bool _S3;
    if((dot(_S2, _S2)) > 0.0)
    {
        _S3 = (distance(_S2, front.xyz)) < (front.w);
    }
    else
    {
        _S3 = false;
    }
    return _S3;
}

float frontShare_0(vec2 uv_1)
{
    if((front.w) <= 0.0)
    {
        return 0.0;
    }
    ivec2 _S4 = (textureSize((screen_position), 0));
    vec2 px_0 = 0.5 / vec2(_S4);
    float _S5 = px_0.x;
    float _S6 = px_0.y;
    vec2 _S7 = vec2(_S5, _S6);
    return 0.25 * (float(inFront_0(uv_1 + _S7)) + float(inFront_0(uv_1 + vec2(- _S5, _S6))) + float(inFront_0(uv_1 + vec2(_S5, - _S6))) + float(inFront_0(uv_1 - _S7)));
}

vec3 pictureAt_0(vec2 uv_2)
{
    float share_0 = frontShare_0(uv_2);
    bool _S8;
    if((blur.y) <= 0.0)
    {
        _S8 = true;
    }
    else
    {
        _S8 = share_0 >= 1.0;
    }
    if(_S8)
    {
        return (texture((screen_color), (uv_2))).xyz * mix(1.0 - blur.z, 1.0, share_0);
    }
    const vec3 _S9 = vec3(0.0);
    int i_0 = 0;
    vec3 sum_0 = _S9;
    float all_0 = 0.0;
    for(;;)
    {
        if(i_0 < 48)
        {
        }
        else
        {
            break;
        }
        float _S10 = float(i_0);
        float r_0 = sqrt((_S10 + 0.5) / 48.0);
        float a_0 = _S10 * 2.3999600410461426;
        float w_0 = exp(-2.0 * r_0 * r_0);
        vec2 at_0 = clamp(uv_2 + vec2(cos(a_0), sin(a_0)) * r_0 * blur.xy, vec2(0.0010000000474974513), vec2(0.99900001287460327));
        if(inFront_0(at_0))
        {
            i_0 = i_0 + 1;
            continue;
        }
        float all_1 = all_0 + w_0;
        sum_0 = sum_0 + (texture((screen_color), (at_0))).xyz * w_0;
        all_0 = all_1;
        i_0 = i_0 + 1;
    }
    vec3 behind_0;
    if(all_0 > 0.0)
    {
        behind_0 = sum_0 / all_0;
    }
    else
    {
        behind_0 = (texture((screen_color), (uv_2))).xyz;
    }
    return mix(behind_0 * (1.0 - blur.z), (texture((screen_color), (uv_2))).xyz, vec3(share_0));
}

float ditherAt_0(vec2 cell_0)
{
    vec2 result_0;
    float _S11 = cell_0[0];
    result_0[0] = ((((_S11) < 0.0) ? -mod(-(_S11),abs((4.0))) : mod((_S11),abs((4.0)))));
    float _S12 = cell_0[1];
    result_0[1] = ((((_S12) < 0.0) ? -mod(-(_S12),abs((4.0))) : mod((_S12),abs((4.0)))));
    vec2 p_0 = floor(result_0);
    vec2 hi_0 = floor(p_0 / 2.0);
    vec2 lo_0 = p_0 - hi_0 * 2.0;
    float _S13 = 2.0 * lo_0.x + 3.0 * lo_0.y;
    float _S14 = 2.0 * hi_0.x + 3.0 * hi_0.y;
    return (4.0 * ((((_S13) < 0.0) ? -mod(-(_S13),abs((4.0))) : mod((_S13),abs((4.0))))) + ((((_S14) < 0.0) ? -mod(-(_S14),abs((4.0))) : mod((_S14),abs((4.0))))) + 0.5) / 16.0;
}

vec3 toned_0(vec3 c_0, vec2 uv_3, vec2 cell_1)
{
    const vec3 LUMA_0 = vec3(0.29899999499320984, 0.58700001239776611, 0.11400000005960464);
    vec3 _S15 = c_0 * tone_levels.x;
    vec3 _S16 = _S15 * vec3(1.0 + 0.2199999988079071 * tone_colour.x + 0.10000000149011612 * tone_colour.y, 1.0 + 0.039999999105930328 * tone_colour.x - 0.11999999731779099 * tone_colour.y, 1.0 - 0.2800000011920929 * tone_colour.x + 0.10000000149011612 * tone_colour.y);
    vec3 _S17 = (_S16 * (dot(_S15, LUMA_0) / max(dot(_S16, LUMA_0), 9.9999997473787516e-05)) - 0.44999998807907104) * tone_levels.y + 0.44999998807907104;
    float l_0 = clamp(dot(_S17, LUMA_0), 0.0, 1.0);
    float _S18 = 1.0 - l_0;
    vec2 out2_0 = (uv_3 - 0.5) * 1.4140000343322754;
    vec3 _S19 = (tone_levels.w + clamp(l_0 + (_S17 - l_0) * tone_levels.z + (tone_shadows.xyz * _S18 * _S18 + tone_lights.xyz * l_0 * l_0), vec3(0.0), vec3(1.0)) * (1.0 - tone_levels.w)) * (1.0 - tone_colour.z * smoothstep(0.25, 1.0, dot(out2_0, out2_0)));
    vec3 _S20;
    if((tone_colour.w) > 1.5)
    {
        float n_0 = tone_colour.w - 1.0;
        _S20 = floor(_S19 * n_0 + ditherAt_0(cell_1)) / n_0;
    }
    else
    {
        _S20 = _S19;
    }
    return _S20;
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_uv;

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    vec2 _S21 = gl_FragCoord.xy;
    bool _S22;
    if((retro.x) > 0.5)
    {
        _S22 = (retro.y) > 0.5;
    }
    else
    {
        _S22 = false;
    }
    vec2 uv_4;
    vec2 cell_2;
    if(_S22)
    {
        float fill_0 = clamp(retro.z, 0.05000000074505806, 1.0);
        float u_0 = (pass_uv.x - 0.5) / fill_0 + 0.5;
        if(u_0 < 0.0)
        {
            _S22 = true;
        }
        else
        {
            _S22 = u_0 > 1.0;
        }
        if(_S22)
        {
            pout_0.fragColor_0 = vec4(0.0, 0.0, 0.0, 1.0);
            entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
            return;
        }
        vec2 cell_3 = floor(vec2(u_0, pass_uv.y) * retro.xy);
        vec2 mid_0 = (cell_3 + 0.5) / retro.xy;
        uv_4 = vec2((mid_0.x - 0.5) * fill_0 + 0.5, mid_0.y);
        cell_2 = cell_3;
    }
    else
    {
        uv_4 = pass_uv;
        cell_2 = _S21;
    }
    vec3 pixColor_0 = pictureAt_0(uv_4);
    pout_0.fragColor_0 = vec4(toned_0(pixColor_0, pass_uv, cell_2), 1.0);
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

