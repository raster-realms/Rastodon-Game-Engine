// made from buffer_preview.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D preview_tex;

uniform float overlay_alpha;
uniform int preview_mode;
uniform int preview_vis_mode;
uniform float preview_near;
uniform float preview_far;
uniform int preview_linear_depth;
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

vec3 hsv2rgb_0(vec3 c_0)
{
    const vec3 _S2 = vec3(1.0, 1.0, 1.0);
    return c_0.z * mix(_S2, clamp(abs(fract(c_0.xxx + vec3(1.0, 0.66666668653488159, 0.3333333432674408)) * 6.0 - vec3(3.0, 3.0, 3.0)) - _S2, vec3(0.0), vec3(1.0)), vec3(c_0.y));
}

vec3 pick_id_to_color_0(vec3 encoded_rgb_0)
{
    float oid_0 = floor(encoded_rgb_0.x * 255.0 + 0.5) * 6.5536e+04 + floor(encoded_rgb_0.y * 255.0 + 0.5) * 256.0 + floor(encoded_rgb_0.z * 255.0 + 0.5);
    if(oid_0 < 0.5)
    {
        return vec3(0.0);
    }
    return hsv2rgb_0(vec3(fract((oid_0 - 1.0) * 0.6180340051651001), 0.77999997138977051, 0.92000001668930054));
}

float linearize_depth_0(float rawDepth_0, float nearZ_0, float farZ_0)
{
    return 2.0 * nearZ_0 / (nearZ_0 + farZ_0 - rawDepth_0 * (farZ_0 - nearZ_0));
}

vec3 depth_to_color_0(float rawDepth_1, float nearZ_1, float farZ_1)
{
    if(rawDepth_1 <= 9.9999997473787516e-05)
    {
        return vec3(0.0);
    }
    bool _S3;
    if((preview_linear_depth) > 0)
    {
        _S3 = farZ_1 > nearZ_1;
    }
    else
    {
        _S3 = false;
    }
    float norm_0;
    if(_S3)
    {
        norm_0 = clamp((linearize_depth_0(rawDepth_1, nearZ_1, farZ_1) - nearZ_1) / (farZ_1 - nearZ_1), 0.0, 1.0);
    }
    else
    {
        norm_0 = rawDepth_1;
    }
    float _S4 = (1.0 - norm_0) * 0.72000002861022949;
    if(norm_0 > 0.0010000000474974513)
    {
        norm_0 = 0.94999998807907104;
    }
    else
    {
        norm_0 = 0.0;
    }
    return hsv2rgb_0(vec3(_S4, 0.85000002384185791, norm_0));
}

float overlay_content_mask_0(vec4 s_0)
{
    return clamp(max(s_0.w, dot(s_0.xyz, vec3(0.29899999499320984, 0.58700001239776611, 0.11400000005960464))), 0.0, 1.0);
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_uv;

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    vec4 s_1 = (texture((preview_tex), (pass_uv)));
    bool overlay_0 = (preview_mode) > 0;
    if((preview_vis_mode) == 2)
    {
        vec3 col_0 = pick_id_to_color_0(s_1.xyz);
        if(overlay_0)
        {
            float a_0 = overlay_alpha * step(9.99999997475242708e-07, dot(col_0, col_0));
            pout_0.fragColor_0 = vec4(col_0 * a_0, a_0);
        }
        else
        {
            pout_0.fragColor_0 = vec4(col_0, 1.0);
        }
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    if((preview_vis_mode) == 1)
    {
        float _S5 = s_1.x;
        vec3 col_1 = depth_to_color_0(_S5, preview_near, preview_far);
        if(overlay_0)
        {
            float a_1 = overlay_alpha * step(0.0010000000474974513, _S5);
            pout_0.fragColor_0 = vec4(col_1 * a_1, a_1);
        }
        else
        {
            pout_0.fragColor_0 = vec4(col_1, 1.0);
        }
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    if(overlay_0)
    {
        float a_2 = overlay_alpha * overlay_content_mask_0(s_1);
        pout_0.fragColor_0 = vec4(s_1.xyz * a_2, a_2);
    }
    else
    {
        pout_0.fragColor_0 = vec4(s_1.xyz, 1.0);
    }
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

