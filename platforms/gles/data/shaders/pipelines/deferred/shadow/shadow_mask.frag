// made from shadow_mask.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D screen_depth;

uniform sampler2D screen_position;

uniform sampler2D screen_normal;

uniform sampler2D light_shadowmap_dynamic;

uniform sampler2D light_shadowmap;

uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
uniform vec3 light_pos;
uniform vec3 light_dir;
uniform mat4x4 light_projection_view;
uniform mat4x4  light_omni_projview[6];
uniform mat4x4  light_sun_cascade_projview[4];
uniform vec4 light_sun_cascade_splits;
uniform int sun_cascade_count;
uniform int sun_world_static;
uniform mat4x4 light_sun_world_projview;
uniform vec4 light_col_pow;
uniform float light_range;
uniform float spot_cos_angle;
uniform int light_type;
uniform int use_dynamic_shadow;
uniform int omni_shadow_baked;
uniform int static_shadow_baked;
uniform int cast_shadows;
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

mat4x4 sun_cascade_matrix_0(int cascade_0)
{
    if(cascade_0 <= 0)
    {
        return light_sun_cascade_projview[0];
    }
    if(cascade_0 == 1)
    {
        return light_sun_cascade_projview[1];
    }
    if(cascade_0 == 2)
    {
        return light_sun_cascade_projview[2];
    }
    return light_sun_cascade_projview[3];
}

float sun_cascade_margin_from_ls_0(vec3 ls_0)
{
    vec4 distToEdges_0;
    distToEdges_0.xy = vec2(0.98000001907348633) - abs(ls_0.xy);
    float _S2 = ls_0.z;
    distToEdges_0[2] = _S2 - -0.98000001907348633;
    distToEdges_0[3] = 0.98000001907348633 - _S2;
    return min(min(distToEdges_0.x, distToEdges_0.y), min(distToEdges_0.z, distToEdges_0.w));
}

int sun_find_cascade_0(vec3 fragWorldPos_0, int cc_0, out float outMargin_0)
{
    outMargin_0 = -1.0;
    int i_0 = 0;
    for(;;)
    {
        if(i_0 < cc_0)
        {
        }
        else
        {
            break;
        }
        vec4 lsp_0 = (((sun_cascade_matrix_0(i_0)) * (vec4(fragWorldPos_0, 1.0))));
        float margin_0 = sun_cascade_margin_from_ls_0(lsp_0.xyz / lsp_0.w);
        if(margin_0 > 0.0)
        {
            outMargin_0 = margin_0;
            return i_0;
        }
        i_0 = i_0 + 1;
    }
    return cc_0 - 1;
}

float slope_scaled_bias_0(vec3 N_0, vec3 L_0, float minBias_0, float maxBias_0)
{
    float ndl_0 = clamp(dot(N_0, L_0), 0.0, 1.0);
    return clamp(minBias_0 + maxBias_0 * (sqrt(max(1.0 - ndl_0 * ndl_0, 0.0)) / max(ndl_0, 0.10000000149011612)), minBias_0, maxBias_0 * 2.0);
}

float sun_cascade_split_at_0(int splitIndex_0)
{
    if(splitIndex_0 <= 0)
    {
        return light_sun_cascade_splits.x;
    }
    if(splitIndex_0 == 1)
    {
        return light_sun_cascade_splits.y;
    }
    if(splitIndex_0 == 2)
    {
        return light_sun_cascade_splits.z;
    }
    return light_sun_cascade_splits.w;
}

float sun_cascade_near_z_0(int ci_0)
{
    if(ci_0 <= 0)
    {
        return 0.0;
    }
    return sun_cascade_split_at_0(ci_0 - 1);
}

float sun_cascade_far_z_0(int ci_1)
{
    return sun_cascade_split_at_0(ci_1);
}

float sun_next_cascade_blend_amount_0(int ci_2, float viewDepth_0, float cascadeMargin_0)
{
    float splitFar_0 = sun_cascade_far_z_0(ci_2);
    return clamp(1.0 - max((splitFar_0 - viewDepth_0) / max(splitFar_0 - sun_cascade_near_z_0(ci_2), 0.0010000000474974513), cascadeMargin_0) / 0.15000000596046448, 0.0, 1.0);
}

float sun_cascade_margin_distance_0(int ci_3, vec3 fragWorldPos_1)
{
    vec4 lsp_1 = (((sun_cascade_matrix_0(ci_3)) * (vec4(fragWorldPos_1, 1.0))));
    return sun_cascade_margin_from_ls_0(lsp_1.xyz / lsp_1.w);
}

float sample_sun_world_shadow_hard_0(vec3 fragWorldPos_2, vec3 N_1, vec3 L_1)
{
    vec4 lsp_2 = (((light_sun_world_projview) * (vec4(fragWorldPos_2, 1.0))));
    vec3 ls_1 = lsp_2.xyz / lsp_2.w;
    bool _S3;
    if((any(bvec3((lessThan(ls_1,vec3(-1.0)))))))
    {
        _S3 = true;
    }
    else
    {
        _S3 = (any(bvec3((greaterThan(ls_1,vec3(1.0))))));
    }
    if(_S3)
    {
        return 0.0;
    }
    vec3 ndc_0 = ls_1 * 0.5 + 0.5;
    float _S4;
    if((ndc_0.z - slope_scaled_bias_0(N_1, L_1, 5.999999848427251e-05, 0.00030000001424923539)) > ((texture((light_shadowmap), (ndc_0.xy))).x))
    {
        _S4 = 1.0;
    }
    else
    {
        _S4 = 0.0;
    }
    return _S4;
}

int select_omni_face_0(vec3 dir_0)
{
    vec3 ad_0 = abs(dir_0);
    float _S5 = ad_0.x;
    float _S6 = ad_0.y;
    float _S7 = max(_S5, max(_S6, ad_0.z));
    int _S8;
    if(_S7 == _S5)
    {
        if((dir_0.x) > 0.0)
        {
            _S8 = 0;
        }
        else
        {
            _S8 = 1;
        }
        return _S8;
    }
    if(_S7 == _S6)
    {
        if((dir_0.y) > 0.0)
        {
            _S8 = 2;
        }
        else
        {
            _S8 = 3;
        }
        return _S8;
    }
    if((dir_0.z) > 0.0)
    {
        _S8 = 4;
    }
    else
    {
        _S8 = 5;
    }
    return _S8;
}

float sample_sun_cascade_at_0(int _S9, vec3 _S10, vec3 _S11, vec3 _S12)
{
    int _S13 = max(sun_cascade_count, 1);
    int _S14 = clamp(_S9, 0, _S13 - 1);
    vec4 lsp_3 = (((sun_cascade_matrix_0(_S14)) * (vec4(_S10, 1.0))));
    vec3 ndc_1 = clamp(lsp_3.xyz / lsp_3.w, vec3(-0.99500000476837158), vec3(0.99500000476837158)) * 0.5 + 0.5;
    vec2 uv_0 = vec2((float(_S14) + ndc_1.x) / float(_S13), ndc_1.y);
    float  cascadeBaseBias_0[4];
    cascadeBaseBias_0[0] = 0.0001500000071246177;
    cascadeBaseBias_0[1] = 0.0003499999875202775;
    cascadeBaseBias_0[2] = 0.00079999997979030013;
    cascadeBaseBias_0[3] = 0.0015999999595806003;
    float _S15;
    if((ndc_1.z - slope_scaled_bias_0(_S11, _S12, cascadeBaseBias_0[clamp(_S14, 0, 3)], cascadeBaseBias_0[clamp(_S14, 0, 3)] * 3.0)) > ((texture((light_shadowmap_dynamic), (uv_0))).x))
    {
        _S15 = 1.0;
    }
    else
    {
        _S15 = 0.0;
    }
    return _S15;
}

float sample_sun_csm_shadow_hard_0(vec3 _S16, vec3 _S17, vec3 _S18)
{
    int _S19 = max(sun_cascade_count, 1);
    float cascadeMargin_1 = 0.0;
    int ci_4 = sun_find_cascade_0(_S16, _S19, cascadeMargin_1);
    float viewDepth_1 = - (((viewMatrix) * (vec4(_S16, 1.0)))).z;
    float _S20 = sample_sun_cascade_at_0(ci_4, _S16, _S17, _S18);
    int _S21 = ci_4 + 1;
    float shadow_0;
    if(_S21 < _S19)
    {
        float blend_0 = sun_next_cascade_blend_amount_0(ci_4, viewDepth_1, cascadeMargin_1);
        if(blend_0 > 0.0010000000474974513)
        {
            float blend_1 = blend_0 * clamp(sun_cascade_margin_distance_0(_S21, _S16) / 0.019999999552965164, 0.0, 1.0);
            if(blend_1 > 0.0010000000474974513)
            {
                shadow_0 = mix(_S20, sample_sun_cascade_at_0(_S21, _S16, _S17, _S18), blend_1);
            }
            else
            {
                shadow_0 = _S20;
            }
        }
        else
        {
            shadow_0 = _S20;
        }
    }
    else
    {
        shadow_0 = _S20;
    }
    return shadow_0;
}

float sample_omni_shadow_map_hard_0(vec3 _S22, vec3 _S23, vec3 _S24)
{
    vec3 toFrag_0 = _S22 - light_pos;
    float dist_0 = length(toFrag_0);
    bool _S25;
    if(dist_0 > (light_range))
    {
        _S25 = true;
    }
    else
    {
        _S25 = dist_0 < 9.9999997473787516e-05;
    }
    if(_S25)
    {
        return 0.0;
    }
    int face_0 = select_omni_face_0(toFrag_0 / dist_0);
    vec4 lsp_4 = (((light_omni_projview[face_0]) * (vec4(_S22, 1.0))));
    vec3 ls_2 = lsp_4.xyz / lsp_4.w;
    if((any(bvec3((lessThan(ls_2,vec3(-1.0)))))))
    {
        _S25 = true;
    }
    else
    {
        _S25 = (any(bvec3((greaterThan(ls_2,vec3(1.0))))));
    }
    if(_S25)
    {
        return 0.0;
    }
    vec3 ndc_2 = ls_2 * 0.5 + 0.5;
    float _S26;
    if((ndc_2.z - slope_scaled_bias_0(_S23, _S24, 2.9999999242136255e-05, 0.00030000001424923539)) > ((texture((light_shadowmap), (vec2((float(face_0) + ndc_2.x) / 6.0, ndc_2.y)))).x))
    {
        _S26 = 1.0;
    }
    else
    {
        _S26 = 0.0;
    }
    return _S26;
}

float sample_sun_cascade_at_1(int _S27, vec3 _S28, vec3 _S29, vec3 _S30)
{
    int _S31 = max(sun_cascade_count, 1);
    int _S32 = clamp(_S27, 0, _S31 - 1);
    vec4 lsp_5 = (((sun_cascade_matrix_0(_S32)) * (vec4(_S28, 1.0))));
    vec3 ndc_3 = clamp(lsp_5.xyz / lsp_5.w, vec3(-0.99500000476837158), vec3(0.99500000476837158)) * 0.5 + 0.5;
    vec2 uv_1 = vec2((float(_S32) + ndc_3.x) / float(_S31), ndc_3.y);
    float  cascadeBaseBias_1[4];
    cascadeBaseBias_1[0] = 0.0001500000071246177;
    cascadeBaseBias_1[1] = 0.0003499999875202775;
    cascadeBaseBias_1[2] = 0.00079999997979030013;
    cascadeBaseBias_1[3] = 0.0015999999595806003;
    float _S33;
    if((ndc_3.z - slope_scaled_bias_0(_S29, _S30, cascadeBaseBias_1[clamp(_S32, 0, 3)], cascadeBaseBias_1[clamp(_S32, 0, 3)] * 3.0)) > ((texture((light_shadowmap), (uv_1))).x))
    {
        _S33 = 1.0;
    }
    else
    {
        _S33 = 0.0;
    }
    return _S33;
}

float sample_sun_csm_shadow_hard_1(vec3 _S34, vec3 _S35, vec3 _S36)
{
    int _S37 = max(sun_cascade_count, 1);
    float cascadeMargin_2 = 0.0;
    int ci_5 = sun_find_cascade_0(_S34, _S37, cascadeMargin_2);
    float viewDepth_2 = - (((viewMatrix) * (vec4(_S34, 1.0)))).z;
    float _S38 = sample_sun_cascade_at_1(ci_5, _S34, _S35, _S36);
    int _S39 = ci_5 + 1;
    float shadow_1;
    if(_S39 < _S37)
    {
        float blend_2 = sun_next_cascade_blend_amount_0(ci_5, viewDepth_2, cascadeMargin_2);
        if(blend_2 > 0.0010000000474974513)
        {
            float blend_3 = blend_2 * clamp(sun_cascade_margin_distance_0(_S39, _S34) / 0.019999999552965164, 0.0, 1.0);
            if(blend_3 > 0.0010000000474974513)
            {
                shadow_1 = mix(_S38, sample_sun_cascade_at_1(_S39, _S34, _S35, _S36), blend_3);
            }
            else
            {
                shadow_1 = _S38;
            }
        }
        else
        {
            shadow_1 = _S38;
        }
    }
    else
    {
        shadow_1 = _S38;
    }
    return shadow_1;
}

float sample_directional_shadow_hard_0(vec3 _S40, vec3 _S41, vec3 _S42, bool _S43)
{
    vec4 fragPosLightSpace_0 = (((light_projection_view) * (vec4(_S40, 1.0))));
    vec3 lightSpace_0 = fragPosLightSpace_0.xyz / fragPosLightSpace_0.w;
    bool _S44;
    if((any(bvec3((lessThan(lightSpace_0,vec3(-1.0)))))))
    {
        _S44 = true;
    }
    else
    {
        _S44 = (any(bvec3((greaterThan(lightSpace_0,vec3(1.0))))));
    }
    float _S45;
    if(_S44)
    {
        if(_S43)
        {
            _S45 = 0.0;
        }
        else
        {
            _S45 = 1.0;
        }
        return _S45;
    }
    vec3 ndc_4 = lightSpace_0 * 0.5 + 0.5;
    if((ndc_4.z - slope_scaled_bias_0(_S41, _S42, 4.9999998736893758e-05, 0.00039999998989515007)) > ((texture((light_shadowmap), (ndc_4.xy))).x))
    {
        _S45 = 1.0;
    }
    else
    {
        _S45 = 0.0;
    }
    return _S45;
}

float sample_omni_shadow_map_hard_1(vec3 _S46, vec3 _S47, vec3 _S48)
{
    vec3 toFrag_1 = _S46 - light_pos;
    float dist_1 = length(toFrag_1);
    bool _S49;
    if(dist_1 > (light_range))
    {
        _S49 = true;
    }
    else
    {
        _S49 = dist_1 < 9.9999997473787516e-05;
    }
    if(_S49)
    {
        return 0.0;
    }
    int face_1 = select_omni_face_0(toFrag_1 / dist_1);
    vec4 lsp_6 = (((light_omni_projview[face_1]) * (vec4(_S46, 1.0))));
    vec3 ls_3 = lsp_6.xyz / lsp_6.w;
    if((any(bvec3((lessThan(ls_3,vec3(-1.0)))))))
    {
        _S49 = true;
    }
    else
    {
        _S49 = (any(bvec3((greaterThan(ls_3,vec3(1.0))))));
    }
    if(_S49)
    {
        return 0.0;
    }
    vec3 ndc_5 = ls_3 * 0.5 + 0.5;
    float _S50;
    if((ndc_5.z - slope_scaled_bias_0(_S47, _S48, 2.9999999242136255e-05, 0.00030000001424923539)) > ((texture((light_shadowmap_dynamic), (vec2((float(face_1) + ndc_5.x) / 6.0, ndc_5.y)))).x))
    {
        _S50 = 1.0;
    }
    else
    {
        _S50 = 0.0;
    }
    return _S50;
}

float sample_directional_shadow_hard_1(vec3 _S51, vec3 _S52, vec3 _S53, bool _S54)
{
    vec4 fragPosLightSpace_1 = (((light_projection_view) * (vec4(_S51, 1.0))));
    vec3 lightSpace_1 = fragPosLightSpace_1.xyz / fragPosLightSpace_1.w;
    bool _S55;
    if((any(bvec3((lessThan(lightSpace_1,vec3(-1.0)))))))
    {
        _S55 = true;
    }
    else
    {
        _S55 = (any(bvec3((greaterThan(lightSpace_1,vec3(1.0))))));
    }
    float _S56;
    if(_S55)
    {
        if(_S54)
        {
            _S56 = 0.0;
        }
        else
        {
            _S56 = 1.0;
        }
        return _S56;
    }
    vec3 ndc_6 = lightSpace_1 * 0.5 + 0.5;
    if((ndc_6.z - slope_scaled_bias_0(_S52, _S53, 4.9999998736893758e-05, 0.00039999998989515007)) > ((texture((light_shadowmap_dynamic), (ndc_6.xy))).x))
    {
        _S56 = 1.0;
    }
    else
    {
        _S56 = 0.0;
    }
    return _S56;
}

float compute_shadow_factor_0(vec3 fragWorldPos_3, vec3 fragWorldNormal_0, vec3 toLight_0)
{
    bool useShadow_0;
    if((light_type) == 3)
    {
        useShadow_0 = (omni_shadow_baked) > 0;
    }
    else
    {
        if((static_shadow_baked) > 0)
        {
            useShadow_0 = (cast_shadows) > 0;
        }
        else
        {
            useShadow_0 = false;
        }
    }
    if(!useShadow_0)
    {
        return 0.0;
    }
    bool infiniteLight_0 = (light_type) == 0;
    if((light_type) == 0)
    {
        useShadow_0 = (sun_world_static) > 0;
    }
    else
    {
        useShadow_0 = false;
    }
    if(useShadow_0)
    {
        return max(sample_sun_csm_shadow_hard_0(fragWorldPos_3, fragWorldNormal_0, toLight_0), sample_sun_world_shadow_hard_0(fragWorldPos_3, fragWorldNormal_0, toLight_0));
    }
    float lightShadow_0;
    if((light_type) == 3)
    {
        lightShadow_0 = sample_omni_shadow_map_hard_0(fragWorldPos_3, fragWorldNormal_0, toLight_0);
    }
    else
    {
        if((light_type) == 0)
        {
            lightShadow_0 = sample_sun_csm_shadow_hard_1(fragWorldPos_3, fragWorldNormal_0, toLight_0);
        }
        else
        {
            lightShadow_0 = sample_directional_shadow_hard_0(fragWorldPos_3, fragWorldNormal_0, toLight_0, infiniteLight_0);
        }
    }
    if((use_dynamic_shadow) > 0)
    {
        float dynShadow_0;
        if((light_type) == 3)
        {
            dynShadow_0 = sample_omni_shadow_map_hard_1(fragWorldPos_3, fragWorldNormal_0, toLight_0);
        }
        else
        {
            if((light_type) == 0)
            {
                dynShadow_0 = sample_sun_csm_shadow_hard_0(fragWorldPos_3, fragWorldNormal_0, toLight_0);
            }
            else
            {
                dynShadow_0 = sample_directional_shadow_hard_1(fragWorldPos_3, fragWorldNormal_0, toLight_0, infiniteLight_0);
            }
        }
        lightShadow_0 = max(lightShadow_0, dynShadow_0);
    }
    else
    {
    }
    return lightShadow_0;
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_uv;

void main()
{
    const vec4 _S57 = vec4(0.0);
    Targets_0 pout_0 = Targets_x24init_0(_S57);
    if(((texture((screen_depth), (pass_uv))).x) >= 0.99989998340606689)
    {
        pout_0.fragColor_0 = vec4(0.0, 0.0, 0.0, 1.0);
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    vec3 fragWorldPos_4 = (texture((screen_position), (pass_uv))).xyz;
    vec3 fragWorldNormal_1 = normalize((texture((screen_normal), (pass_uv))).xyz);
    if((light_col_pow.w) <= 0.0)
    {
        pout_0.fragColor_0 = _S57;
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    float distAtten_0;
    float spotFactor_0;
    vec3 toLight_1;
    if((light_type) == 0)
    {
        toLight_1 = normalize(- light_dir);
        distAtten_0 = 1.0;
        spotFactor_0 = 1.0;
    }
    else
    {
        vec3 lightDelta_0 = light_pos - fragWorldPos_4;
        float dist_2 = length(lightDelta_0);
        vec3 toLight_2 = lightDelta_0 / max(dist_2, 9.9999997473787516e-05);
        float _S58 = clamp(1.0 - pow(dist_2 / max(light_range, 0.0099999997764825821), 2.0), 0.0, 1.0);
        if((light_type) == 2)
        {
            distAtten_0 = smoothstep(spot_cos_angle, spot_cos_angle + 0.05000000074505806, dot(- toLight_2, normalize(light_dir)));
        }
        else
        {
            distAtten_0 = 1.0;
        }
        float _S59 = distAtten_0;
        toLight_1 = toLight_2;
        distAtten_0 = _S58;
        spotFactor_0 = _S59;
    }
    bool _S60;
    if((dot(toLight_1, fragWorldNormal_1)) > 0.0)
    {
        _S60 = distAtten_0 > 0.0;
    }
    else
    {
        _S60 = false;
    }
    if(_S60)
    {
        _S60 = spotFactor_0 > 0.0;
    }
    else
    {
        _S60 = false;
    }
    float shadow_2;
    if(_S60)
    {
        shadow_2 = compute_shadow_factor_0(fragWorldPos_4, fragWorldNormal_1, toLight_1);
    }
    else
    {
        shadow_2 = 0.0;
    }
    pout_0.fragColor_0 = vec4(shadow_2, 0.0, 0.0, 1.0);
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

