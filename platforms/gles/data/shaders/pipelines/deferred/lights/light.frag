// made from light.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D screen_emission;

uniform sampler2D screen_depth;

uniform sampler2D screen_position;

uniform sampler2D screen_normal;

uniform sampler2D light_projection_mask;

uniform sampler2D light_shadow_mask;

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
uniform int use_projection_mask;
uniform int use_dynamic_shadow;
uniform int omni_shadow_baked;
uniform int static_shadow_baked;
uniform int cast_shadows;
uniform int use_blurred_shadow;
uniform float lambert_scale;
uniform float ambient_light;
uniform int num_lights;
const vec2  cPoissonDisk16_0[16] = vec2[](vec2(-0.94201624393463135, -0.39906215667724609), vec2(0.94558608531951904, -0.76890724897384644), vec2(-0.09418410062789917, -0.92938870191574097), vec2(0.34495937824249268, 0.29387760162353516), vec2(-0.9158858060836792, 0.45771431922912598), vec2(-0.81544232368469238, -0.87912464141845703), vec2(-0.38277542591094971, 0.27676844596862793), vec2(0.97484397888183594, 0.75648379325866699), vec2(0.44323325157165527, -0.97511553764343262), vec2(0.5374298095703125, -0.47373420000076294), vec2(-0.2649691104888916, -0.41893023252487183), vec2(0.79197514057159424, 0.19090187549591064), vec2(-0.24188840389251709, 0.99706506729125977), vec2(-0.81409955024719238, 0.914375901222229), vec2(0.19984126091003418, 0.78641366958618164), vec2(0.14383161067962646, -0.14100790023803711));
struct Targets_0
{
    vec4 fragEmission_0;
};

Targets_0 Targets_x24init_0(vec4 fragEmission_1)
{
    Targets_0 _S1;
    _S1.fragEmission_0 = fragEmission_1;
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

float sun_normal_offset_world_0(int ci_0)
{
    if(ci_0 <= 0)
    {
        return 0.019999999552965164;
    }
    if(ci_0 == 1)
    {
        return 0.05000000074505806;
    }
    if(ci_0 == 2)
    {
        return 0.11999999731779099;
    }
    return 0.25;
}

float slope_scaled_bias_0(vec3 N_0, vec3 L_0, float minBias_0, float maxBias_0)
{
    float ndl_0 = clamp(dot(N_0, L_0), 0.0, 1.0);
    return clamp(minBias_0 + maxBias_0 * (sqrt(max(1.0 - ndl_0 * ndl_0, 0.0)) / max(ndl_0, 0.10000000149011612)), minBias_0, maxBias_0 * 2.0);
}

vec2 compute_receiver_plane_depth_bias_0(vec3 ddx_0, vec3 ddy_0)
{
    vec2 biasUV_0;
    float _S3 = ddy_0.y;
    float _S4 = ddx_0.z;
    float _S5 = ddx_0.y;
    float _S6 = ddy_0.z;
    biasUV_0[0] = _S3 * _S4 - _S5 * _S6;
    float _S7 = ddy_0.x;
    float _S8 = ddx_0.x;
    biasUV_0[1] = - _S7 * _S4 + _S8 * _S6;
    float det_0 = _S8 * _S3 - _S5 * _S7;
    vec2 _S9 = biasUV_0 / (float((int(sign((det_0))))) * max(abs(det_0), 1.00000001335143196e-10));
    biasUV_0 = _S9;
    return _S9;
}

float ign_noise_0(vec2 fragCoord_0)
{
    return fract(52.982917785644531 * fract(dot(fragCoord_0, vec2(0.067110560834407806, 0.0058371499180793762))));
}

mat2x2 random_rotation_0(vec2 fragCoord_1)
{
    float a_0 = ign_noise_0(fragCoord_1) * 6.2831854820251465;
    float c_0 = cos(a_0);
    float s_0 = sin(a_0);
    return mat2x2(c_0, - s_0, s_0, c_0);
}

float sun_pcf_radius_0(int ci_1)
{
    if(ci_1 <= 0)
    {
        return 0.55000001192092896;
    }
    if(ci_1 == 1)
    {
        return 0.72000002861022949;
    }
    if(ci_1 == 2)
    {
        return 0.94999998807907104;
    }
    return 1.4500000476837158;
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

float sun_cascade_near_z_0(int ci_2)
{
    if(ci_2 <= 0)
    {
        return 0.0;
    }
    return sun_cascade_split_at_0(ci_2 - 1);
}

float sun_cascade_far_z_0(int ci_3)
{
    return sun_cascade_split_at_0(ci_3);
}

float sun_next_cascade_blend_amount_0(int ci_4, float viewDepth_0, float cascadeMargin_0)
{
    float splitFar_0 = sun_cascade_far_z_0(ci_4);
    return clamp(1.0 - max((splitFar_0 - viewDepth_0) / max(splitFar_0 - sun_cascade_near_z_0(ci_4), 0.0010000000474974513), cascadeMargin_0) / 0.15000000596046448, 0.0, 1.0);
}

float sun_cascade_margin_distance_0(int ci_5, vec3 fragWorldPos_1, vec3 N_1, vec3 L_1)
{
    vec3 Nn_0 = normalize(N_1);
    vec4 lsp_1 = (((sun_cascade_matrix_0(ci_5)) * (vec4(fragWorldPos_1 + Nn_0 * (sun_normal_offset_world_0(ci_5) * clamp(dot(Nn_0, normalize(L_1)), 0.0, 1.0)), 1.0))));
    return sun_cascade_margin_from_ls_0(lsp_1.xyz / lsp_1.w);
}

struct ScreenVaryings_0
{
    vec4 clip_0;
    vec2 pass_pos_0;
    vec2 pass_uv_0;
};

float sample_sun_world_shadow_0(ScreenVaryings_0 pin_0, vec3 fragWorldPos_2, vec3 N_2, vec3 L_2)
{
    vec3 Nn_1 = normalize(N_2);
    float ndl_1 = clamp(dot(Nn_1, normalize(L_2)), 0.0, 1.0);
    ivec2 _S10 = (textureSize((light_shadowmap), 0));
    vec2 _S11 = vec2(_S10);
    vec2 _S12 = 1.0 / _S11;
    vec4 lsp_2 = (((light_sun_world_projview) * (vec4(fragWorldPos_2 + Nn_1 * (2.0 / max(length(vec3(light_sun_world_projview[0][0], light_sun_world_projview[1][0], light_sun_world_projview[2][0])), 9.99999997475242708e-07) / _S11.x * 1.5 * (1.0 - ndl_1 * 0.5)), 1.0))));
    vec3 ls_1 = lsp_2.xyz / lsp_2.w;
    bool _S13;
    if((any(bvec3((lessThan(ls_1,vec3(-1.0)))))))
    {
        _S13 = true;
    }
    else
    {
        _S13 = (any(bvec3((greaterThan(ls_1,vec3(1.0))))));
    }
    if(_S13)
    {
        return 0.0;
    }
    vec3 _S14 = ls_1 * 0.5 + 0.5;
    float _S15 = slope_scaled_bias_0(Nn_1, L_2, 3.9999998989515007e-05, 0.00019999999494757503);
    mat2x2 _S16 = random_rotation_0(pin_0.clip_0.xy);
    int i_1 = 0;
    float shadow_0 = 0.0;
    for(;;)
    {
        if(i_1 < 16)
        {
        }
        else
        {
            break;
        }
        vec2 _S17 = 0.5 * _S12;
        float _S18;
        if((_S14.z - _S15) > ((texture((light_shadowmap), (clamp(_S14.xy + (((_S16) * (cPoissonDisk16_0[i_1]))) * _S12 * 1.2000000476837158, _S17, 1.0 - _S17)))).x))
        {
            _S18 = 1.0;
        }
        else
        {
            _S18 = 0.0;
        }
        float shadow_1 = shadow_0 + _S18;
        i_1 = i_1 + 1;
        shadow_0 = shadow_1;
    }
    return smoothstep(0.039999999105930328, 0.95999997854232788, shadow_0 / 16.0);
}

float sample_sun_cascade_at_pcf_0(ScreenVaryings_0 _S19, int _S20, vec3 _S21, vec3 _S22, vec3 _S23)
{
    int _S24 = max(sun_cascade_count, 1);
    int _S25 = clamp(_S20, 0, _S24 - 1);
    vec3 Nn_2 = normalize(_S22);
    vec4 lsp_3 = (((sun_cascade_matrix_0(_S25)) * (vec4(_S21 + Nn_2 * (sun_normal_offset_world_0(_S25) * clamp(dot(Nn_2, normalize(_S23)), 0.0, 1.0)), 1.0))));
    vec3 ls_2 = lsp_3.xyz / lsp_3.w;
    bool _S26;
    if((any(bvec3((lessThan(ls_2,vec3(-1.0)))))))
    {
        _S26 = true;
    }
    else
    {
        _S26 = (any(bvec3((greaterThan(ls_2,vec3(1.0))))));
    }
    if(_S26)
    {
        return 0.0;
    }
    vec3 ndc_0 = ls_2 * 0.5 + 0.5;
    float currentDepth_0 = ndc_0.z;
    ivec2 _S27 = (textureSize((light_shadowmap_dynamic), 0));
    vec2 _S28 = vec2(_S27);
    float ccF_0 = float(_S24);
    vec2 _S29 = 1.0 / vec2(_S28.x / ccF_0, _S28.y);
    float _S30 = float(_S25);
    float _S31 = _S30 / ccF_0;
    float _S32 = (_S30 + 1.0) / ccF_0;
    vec2 uv_0 = vec2((_S30 + ndc_0.x) / ccF_0, ndc_0.y);
    const float  cascadeBaseBias_0[4] = float[](0.00025000001187436283, 0.00050000002374872565, 0.0010000000474974513, 0.0020000000949949026);
    int _S33 = clamp(_S25, 0, 3);
    float _S34 = slope_scaled_bias_0(Nn_2, _S23, cascadeBaseBias_0[_S33], cascadeBaseBias_0[_S33] * 1.5);
    float _S35 = cascadeBaseBias_0[_S33] * 0.5;
    vec3 uvd_0 = vec3(uv_0, currentDepth_0);
    float planeBiasClamp_0 = cascadeBaseBias_0[_S33] * 8.0;
    vec2 _S36 = clamp(compute_receiver_plane_depth_bias_0(dFdx(uvd_0), dFdy(uvd_0)), vec2(- planeBiasClamp_0), vec2(planeBiasClamp_0));
    mat2x2 _S37 = random_rotation_0(_S19.clip_0.xy);
    float _S38 = sun_pcf_radius_0(_S25);
    int i_2 = 0;
    float shadow_2 = 0.0;
    for(;;)
    {
        if(i_2 < 24)
        {
        }
        else
        {
            break;
        }
        int _S39 = i_2 % 16;
        vec2 disk_0;
        if(i_2 >= 16)
        {
            disk_0 = vec2(cPoissonDisk16_0[_S39].y, - cPoissonDisk16_0[_S39].x) * 0.72000002861022949;
        }
        else
        {
            disk_0 = cPoissonDisk16_0[_S39];
        }
        vec2 offset_0 = (((_S37) * (disk_0))) * _S29 * _S38;
        vec2 _S40 = uv_0 + offset_0;
        vec2 sUV_0 = _S40;
        float _S41 = 0.5 * _S29.x;
        sUV_0[0] = clamp(_S40.x, _S31 + _S41, _S32 - _S41);
        float _S42 = 0.5 * _S29.y;
        sUV_0[1] = clamp(sUV_0.y, _S42, 1.0 - _S42);
        float _S43;
        if((max(currentDepth_0 + dot(offset_0, _S36) - _S34 - _S35, 9.9999997473787516e-06)) > ((texture((light_shadowmap_dynamic), (sUV_0))).x))
        {
            _S43 = 1.0;
        }
        else
        {
            _S43 = 0.0;
        }
        float shadow_3 = shadow_2 + _S43;
        i_2 = i_2 + 1;
        shadow_2 = shadow_3;
    }
    return smoothstep(0.039999999105930328, 0.95999997854232788, shadow_2 / 24.0);
}

float sample_sun_csm_shadow_0(ScreenVaryings_0 _S44, vec3 _S45, vec3 _S46, vec3 _S47)
{
    int _S48 = max(sun_cascade_count, 1);
    float cascadeMargin_1 = 0.0;
    int ci_6 = sun_find_cascade_0(_S45, _S48, cascadeMargin_1);
    float viewDepth_1 = - (((viewMatrix) * (vec4(_S45, 1.0)))).z;
    float _S49 = sample_sun_cascade_at_pcf_0(_S44, ci_6, _S45, _S46, _S47);
    int _S50 = ci_6 + 1;
    float shadow_4;
    if(_S50 < _S48)
    {
        float blend_0 = sun_next_cascade_blend_amount_0(ci_6, viewDepth_1, cascadeMargin_1);
        if(blend_0 > 0.0010000000474974513)
        {
            float blend_1 = blend_0 * clamp(sun_cascade_margin_distance_0(_S50, _S45, _S46, _S47) / 0.019999999552965164, 0.0, 1.0);
            if(blend_1 > 0.0010000000474974513)
            {
                float _S51 = sample_sun_cascade_at_pcf_0(_S44, _S50, _S45, _S46, _S47);
                shadow_4 = mix(_S49, _S51, blend_1);
            }
            else
            {
                shadow_4 = _S49;
            }
        }
        else
        {
            shadow_4 = _S49;
        }
    }
    else
    {
        shadow_4 = _S49;
    }
    return shadow_4;
}

float sample_sun_world_csm_shadow_0(ScreenVaryings_0 pin_1, vec3 fragWorldPos_3, vec3 N_3, vec3 L_3)
{
    float _S52 = sample_sun_csm_shadow_0(pin_1, fragWorldPos_3, N_3, L_3);
    if(_S52 >= 0.99900001287460327)
    {
        return _S52;
    }
    float _S53 = sample_sun_world_shadow_0(pin_1, fragWorldPos_3, N_3, L_3);
    return max(_S52, _S53);
}

int select_omni_face_0(vec3 dir_0)
{
    vec3 ad_0 = abs(dir_0);
    float _S54 = ad_0.x;
    float _S55 = ad_0.y;
    float _S56 = max(_S54, max(_S55, ad_0.z));
    int _S57;
    if(_S56 == _S54)
    {
        if((dir_0.x) > 0.0)
        {
            _S57 = 0;
        }
        else
        {
            _S57 = 1;
        }
        return _S57;
    }
    if(_S56 == _S55)
    {
        if((dir_0.y) > 0.0)
        {
            _S57 = 2;
        }
        else
        {
            _S57 = 3;
        }
        return _S57;
    }
    if((dir_0.z) > 0.0)
    {
        _S57 = 4;
    }
    else
    {
        _S57 = 5;
    }
    return _S57;
}

layout(location = 0) out vec4 entryPointParam_main_fragEmission_0;

in vec2 pass_pos;

in vec2 pass_uv;

float sample_omni_shadow_map_0(ScreenVaryings_0 _S58, vec3 _S59, vec3 _S60, vec3 _S61)
{
    vec3 toFrag_0 = _S59 - light_pos;
    float dist_0 = length(toFrag_0);
    if(dist_0 > (light_range))
    {
        return 0.0;
    }
    if(dist_0 < 9.9999997473787516e-05)
    {
        return 0.0;
    }
    int face_0 = select_omni_face_0(toFrag_0 / dist_0);
    vec4 lsp_4 = (((light_omni_projview[face_0]) * (vec4(_S59, 1.0))));
    vec3 ls_3 = lsp_4.xyz / lsp_4.w;
    bool _S62;
    if((any(bvec3((lessThan(ls_3,vec3(-1.0)))))))
    {
        _S62 = true;
    }
    else
    {
        _S62 = (any(bvec3((greaterThan(ls_3,vec3(1.0))))));
    }
    if(_S62)
    {
        return 0.0;
    }
    vec3 ndc_1 = ls_3 * 0.5 + 0.5;
    float _S63 = ndc_1.z;
    ivec2 _S64 = (textureSize((light_shadowmap), 0));
    vec2 _S65 = 1.0 / vec2(_S64);
    float _S66 = float(face_0);
    float _S67 = _S66 / 6.0;
    float _S68 = (_S66 + 1.0) / 6.0;
    vec2 _S69 = vec2((_S66 + ndc_1.x) / 6.0, ndc_1.y);
    float _S70 = slope_scaled_bias_0(_S60, _S61, 2.9999999242136255e-05, 0.00030000001424923539);
    mat2x2 _S71 = random_rotation_0(_S58.clip_0.xy);
    int i_3 = 0;
    float shadow_5 = 0.0;
    for(;;)
    {
        if(i_3 < 16)
        {
        }
        else
        {
            break;
        }
        vec2 _S72 = _S69 + (((_S71) * (cPoissonDisk16_0[i_3]))) * _S65;
        vec2 sUV_1 = _S72;
        float _S73 = 0.5 * _S65.x;
        sUV_1[0] = clamp(_S72.x, _S67 + _S73, _S68 - _S73);
        float _S74 = 0.5 * _S65.y;
        sUV_1[1] = clamp(sUV_1.y, _S74, 1.0 - _S74);
        float _S75;
        if((_S63 - _S70) > ((texture((light_shadowmap), (sUV_1))).x))
        {
            _S75 = 1.0;
        }
        else
        {
            _S75 = 0.0;
        }
        float shadow_6 = shadow_5 + _S75;
        i_3 = i_3 + 1;
        shadow_5 = shadow_6;
    }
    return shadow_5 / 16.0;
}

float sample_sun_cascade_at_pcf_1(ScreenVaryings_0 _S76, int _S77, vec3 _S78, vec3 _S79, vec3 _S80)
{
    int _S81 = max(sun_cascade_count, 1);
    int _S82 = clamp(_S77, 0, _S81 - 1);
    vec3 Nn_3 = normalize(_S79);
    vec4 lsp_5 = (((sun_cascade_matrix_0(_S82)) * (vec4(_S78 + Nn_3 * (sun_normal_offset_world_0(_S82) * clamp(dot(Nn_3, normalize(_S80)), 0.0, 1.0)), 1.0))));
    vec3 ls_4 = lsp_5.xyz / lsp_5.w;
    bool _S83;
    if((any(bvec3((lessThan(ls_4,vec3(-1.0)))))))
    {
        _S83 = true;
    }
    else
    {
        _S83 = (any(bvec3((greaterThan(ls_4,vec3(1.0))))));
    }
    if(_S83)
    {
        return 0.0;
    }
    vec3 ndc_2 = ls_4 * 0.5 + 0.5;
    float currentDepth_1 = ndc_2.z;
    ivec2 _S84 = (textureSize((light_shadowmap), 0));
    vec2 _S85 = vec2(_S84);
    float ccF_1 = float(_S81);
    vec2 _S86 = 1.0 / vec2(_S85.x / ccF_1, _S85.y);
    float _S87 = float(_S82);
    float _S88 = _S87 / ccF_1;
    float _S89 = (_S87 + 1.0) / ccF_1;
    vec2 uv_1 = vec2((_S87 + ndc_2.x) / ccF_1, ndc_2.y);
    const float  cascadeBaseBias_1[4] = float[](0.00025000001187436283, 0.00050000002374872565, 0.0010000000474974513, 0.0020000000949949026);
    int _S90 = clamp(_S82, 0, 3);
    float _S91 = slope_scaled_bias_0(Nn_3, _S80, cascadeBaseBias_1[_S90], cascadeBaseBias_1[_S90] * 1.5);
    float _S92 = cascadeBaseBias_1[_S90] * 0.5;
    vec3 uvd_1 = vec3(uv_1, currentDepth_1);
    float planeBiasClamp_1 = cascadeBaseBias_1[_S90] * 8.0;
    vec2 _S93 = clamp(compute_receiver_plane_depth_bias_0(dFdx(uvd_1), dFdy(uvd_1)), vec2(- planeBiasClamp_1), vec2(planeBiasClamp_1));
    mat2x2 _S94 = random_rotation_0(_S76.clip_0.xy);
    float _S95 = sun_pcf_radius_0(_S82);
    int i_4 = 0;
    float shadow_7 = 0.0;
    for(;;)
    {
        if(i_4 < 24)
        {
        }
        else
        {
            break;
        }
        int _S96 = i_4 % 16;
        vec2 disk_1;
        if(i_4 >= 16)
        {
            disk_1 = vec2(cPoissonDisk16_0[_S96].y, - cPoissonDisk16_0[_S96].x) * 0.72000002861022949;
        }
        else
        {
            disk_1 = cPoissonDisk16_0[_S96];
        }
        vec2 offset_1 = (((_S94) * (disk_1))) * _S86 * _S95;
        vec2 _S97 = uv_1 + offset_1;
        vec2 sUV_2 = _S97;
        float _S98 = 0.5 * _S86.x;
        sUV_2[0] = clamp(_S97.x, _S88 + _S98, _S89 - _S98);
        float _S99 = 0.5 * _S86.y;
        sUV_2[1] = clamp(sUV_2.y, _S99, 1.0 - _S99);
        float _S100;
        if((max(currentDepth_1 + dot(offset_1, _S93) - _S91 - _S92, 9.9999997473787516e-06)) > ((texture((light_shadowmap), (sUV_2))).x))
        {
            _S100 = 1.0;
        }
        else
        {
            _S100 = 0.0;
        }
        float shadow_8 = shadow_7 + _S100;
        i_4 = i_4 + 1;
        shadow_7 = shadow_8;
    }
    return smoothstep(0.039999999105930328, 0.95999997854232788, shadow_7 / 24.0);
}

float sample_sun_csm_shadow_1(ScreenVaryings_0 _S101, vec3 _S102, vec3 _S103, vec3 _S104)
{
    int _S105 = max(sun_cascade_count, 1);
    float cascadeMargin_2 = 0.0;
    int ci_7 = sun_find_cascade_0(_S102, _S105, cascadeMargin_2);
    float viewDepth_2 = - (((viewMatrix) * (vec4(_S102, 1.0)))).z;
    float _S106 = sample_sun_cascade_at_pcf_1(_S101, ci_7, _S102, _S103, _S104);
    int _S107 = ci_7 + 1;
    float shadow_9;
    if(_S107 < _S105)
    {
        float blend_2 = sun_next_cascade_blend_amount_0(ci_7, viewDepth_2, cascadeMargin_2);
        if(blend_2 > 0.0010000000474974513)
        {
            float blend_3 = blend_2 * clamp(sun_cascade_margin_distance_0(_S107, _S102, _S103, _S104) / 0.019999999552965164, 0.0, 1.0);
            if(blend_3 > 0.0010000000474974513)
            {
                float _S108 = sample_sun_cascade_at_pcf_1(_S101, _S107, _S102, _S103, _S104);
                shadow_9 = mix(_S106, _S108, blend_3);
            }
            else
            {
                shadow_9 = _S106;
            }
        }
        else
        {
            shadow_9 = _S106;
        }
    }
    else
    {
        shadow_9 = _S106;
    }
    return shadow_9;
}

float sample_directional_shadow_0(ScreenVaryings_0 _S109, vec3 _S110, vec3 _S111, vec3 _S112, int _S113)
{
    vec4 fragPosLightSpace_0 = (((light_projection_view) * (vec4(_S110, 1.0))));
    vec3 lightSpace_0 = fragPosLightSpace_0.xyz / fragPosLightSpace_0.w;
    bool _S114;
    if((any(bvec3((lessThan(lightSpace_0,vec3(-1.0)))))))
    {
        _S114 = true;
    }
    else
    {
        _S114 = (any(bvec3((greaterThan(lightSpace_0,vec3(1.0))))));
    }
    float shadow_10;
    if(_S114)
    {
        if(_S113 != 0)
        {
            shadow_10 = 0.0;
        }
        else
        {
            shadow_10 = 1.0;
        }
        return shadow_10;
    }
    vec3 ndc_3 = lightSpace_0 * 0.5 + 0.5;
    float _S115 = ndc_3.z;
    vec2 _S116 = ndc_3.xy;
    ivec2 _S117 = (textureSize((light_shadowmap), 0));
    vec2 _S118 = 1.0 / vec2(_S117);
    float _S119 = slope_scaled_bias_0(_S111, _S112, 4.9999998736893758e-05, 0.00039999998989515007);
    mat2x2 _S120 = random_rotation_0(_S109.clip_0.xy);
    int i_5 = 0;
    shadow_10 = 0.0;
    for(;;)
    {
        if(i_5 < 16)
        {
        }
        else
        {
            break;
        }
        vec2 _S121 = 0.5 * _S118;
        float _S122;
        if((_S115 - _S119) > ((texture((light_shadowmap), (clamp(_S116 + (((_S120) * (cPoissonDisk16_0[i_5]))) * _S118 * 1.25, _S121, 1.0 - _S121)))).x))
        {
            _S122 = 1.0;
        }
        else
        {
            _S122 = 0.0;
        }
        float shadow_11 = shadow_10 + _S122;
        i_5 = i_5 + 1;
        shadow_10 = shadow_11;
    }
    return shadow_10 / 16.0;
}

float sample_omni_shadow_map_1(ScreenVaryings_0 _S123, vec3 _S124, vec3 _S125, vec3 _S126)
{
    vec3 toFrag_1 = _S124 - light_pos;
    float dist_1 = length(toFrag_1);
    if(dist_1 > (light_range))
    {
        return 0.0;
    }
    if(dist_1 < 9.9999997473787516e-05)
    {
        return 0.0;
    }
    int face_1 = select_omni_face_0(toFrag_1 / dist_1);
    vec4 lsp_6 = (((light_omni_projview[face_1]) * (vec4(_S124, 1.0))));
    vec3 ls_5 = lsp_6.xyz / lsp_6.w;
    bool _S127;
    if((any(bvec3((lessThan(ls_5,vec3(-1.0)))))))
    {
        _S127 = true;
    }
    else
    {
        _S127 = (any(bvec3((greaterThan(ls_5,vec3(1.0))))));
    }
    if(_S127)
    {
        return 0.0;
    }
    vec3 ndc_4 = ls_5 * 0.5 + 0.5;
    float _S128 = ndc_4.z;
    ivec2 _S129 = (textureSize((light_shadowmap_dynamic), 0));
    vec2 _S130 = 1.0 / vec2(_S129);
    float _S131 = float(face_1);
    float _S132 = _S131 / 6.0;
    float _S133 = (_S131 + 1.0) / 6.0;
    vec2 _S134 = vec2((_S131 + ndc_4.x) / 6.0, ndc_4.y);
    float _S135 = slope_scaled_bias_0(_S125, _S126, 2.9999999242136255e-05, 0.00030000001424923539);
    mat2x2 _S136 = random_rotation_0(_S123.clip_0.xy);
    int i_6 = 0;
    float shadow_12 = 0.0;
    for(;;)
    {
        if(i_6 < 16)
        {
        }
        else
        {
            break;
        }
        vec2 _S137 = _S134 + (((_S136) * (cPoissonDisk16_0[i_6]))) * _S130;
        vec2 sUV_3 = _S137;
        float _S138 = 0.5 * _S130.x;
        sUV_3[0] = clamp(_S137.x, _S132 + _S138, _S133 - _S138);
        float _S139 = 0.5 * _S130.y;
        sUV_3[1] = clamp(sUV_3.y, _S139, 1.0 - _S139);
        float _S140;
        if((_S128 - _S135) > ((texture((light_shadowmap_dynamic), (sUV_3))).x))
        {
            _S140 = 1.0;
        }
        else
        {
            _S140 = 0.0;
        }
        float shadow_13 = shadow_12 + _S140;
        i_6 = i_6 + 1;
        shadow_12 = shadow_13;
    }
    return shadow_12 / 16.0;
}

float sample_directional_shadow_1(ScreenVaryings_0 _S141, vec3 _S142, vec3 _S143, vec3 _S144, int _S145)
{
    vec4 fragPosLightSpace_1 = (((light_projection_view) * (vec4(_S142, 1.0))));
    vec3 lightSpace_1 = fragPosLightSpace_1.xyz / fragPosLightSpace_1.w;
    bool _S146;
    if((any(bvec3((lessThan(lightSpace_1,vec3(-1.0)))))))
    {
        _S146 = true;
    }
    else
    {
        _S146 = (any(bvec3((greaterThan(lightSpace_1,vec3(1.0))))));
    }
    float shadow_14;
    if(_S146)
    {
        if(_S145 != 0)
        {
            shadow_14 = 0.0;
        }
        else
        {
            shadow_14 = 1.0;
        }
        return shadow_14;
    }
    vec3 ndc_5 = lightSpace_1 * 0.5 + 0.5;
    float _S147 = ndc_5.z;
    vec2 _S148 = ndc_5.xy;
    ivec2 _S149 = (textureSize((light_shadowmap_dynamic), 0));
    vec2 _S150 = 1.0 / vec2(_S149);
    float _S151 = slope_scaled_bias_0(_S143, _S144, 4.9999998736893758e-05, 0.00039999998989515007);
    mat2x2 _S152 = random_rotation_0(_S141.clip_0.xy);
    int i_7 = 0;
    shadow_14 = 0.0;
    for(;;)
    {
        if(i_7 < 16)
        {
        }
        else
        {
            break;
        }
        vec2 _S153 = 0.5 * _S150;
        float _S154;
        if((_S147 - _S151) > ((texture((light_shadowmap_dynamic), (clamp(_S148 + (((_S152) * (cPoissonDisk16_0[i_7]))) * _S150 * 1.25, _S153, 1.0 - _S153)))).x))
        {
            _S154 = 1.0;
        }
        else
        {
            _S154 = 0.0;
        }
        float shadow_15 = shadow_14 + _S154;
        i_7 = i_7 + 1;
        shadow_14 = shadow_15;
    }
    return shadow_14 / 16.0;
}

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    vec3 emissionColor_0 = (texture((screen_emission), (pass_uv))).xyz;
    if(((texture((screen_depth), (pass_uv))).x) >= 1.0)
    {
        pout_0.fragEmission_0 = vec4(emissionColor_0, 1.0);
        entryPointParam_main_fragEmission_0 = pout_0.fragEmission_0;
        return;
    }
    vec3 fragWorldPos_4 = (texture((screen_position), (pass_uv))).xyz;
    vec3 N_4 = (texture((screen_normal), (pass_uv))).xyz;
    if((dot(N_4, N_4)) < 9.99999993922529029e-09)
    {
        pout_0.fragEmission_0 = vec4(emissionColor_0, 1.0);
        entryPointParam_main_fragEmission_0 = pout_0.fragEmission_0;
        return;
    }
    vec3 fragWorldNormal_0 = normalize(N_4);
    if((light_col_pow.w) <= 0.0)
    {
        pout_0.fragEmission_0 = vec4(emissionColor_0.xyz, 1.0);
        entryPointParam_main_fragEmission_0 = pout_0.fragEmission_0;
        return;
    }
    float distAtten_0;
    float spotFactor_0;
    vec3 toLight_0;
    if((light_type) == 0)
    {
        toLight_0 = normalize(- light_dir);
        distAtten_0 = 1.0;
        spotFactor_0 = 1.0;
    }
    else
    {
        vec3 lightDelta_0 = light_pos - fragWorldPos_4;
        float dist_2 = length(lightDelta_0);
        vec3 toLight_1 = lightDelta_0 / max(dist_2, 9.9999997473787516e-05);
        float _S155 = clamp(1.0 - pow(dist_2 / max(light_range, 0.0099999997764825821), 2.0), 0.0, 1.0);
        if((light_type) == 2)
        {
            distAtten_0 = smoothstep(spot_cos_angle, spot_cos_angle + 0.05000000074505806, dot(- toLight_1, normalize(light_dir)));
        }
        else
        {
            distAtten_0 = 1.0;
        }
        float _S156 = distAtten_0;
        toLight_0 = toLight_1;
        distAtten_0 = _S155;
        spotFactor_0 = _S156;
    }
    float lightSurfaceDot_0 = dot(toLight_0, fragWorldNormal_0);
    float lightIntensity_0 = light_col_pow.w * distAtten_0 * spotFactor_0;
    bool _S157;
    if(lightIntensity_0 > 0.0)
    {
        _S157 = distAtten_0 > 0.0;
    }
    else
    {
        _S157 = false;
    }
    if(_S157)
    {
        _S157 = spotFactor_0 > 0.0;
    }
    else
    {
        _S157 = false;
    }
    float lightIllum_0;
    if(_S157)
    {
        float lightIllum_1 = lightIntensity_0 * max(mix(1.0, max(lightSurfaceDot_0, 0.0), clamp(lambert_scale, 0.0, 1.0)), clamp(ambient_light, 0.0, 1.0));
        if((use_projection_mask) > 0)
        {
            vec4 fragPosLightSpace_2 = (((light_projection_view) * (vec4(fragWorldPos_4, 1.0))));
            lightIllum_0 = lightIllum_1 * (texture((light_projection_mask), ((fragPosLightSpace_2 / fragPosLightSpace_2.w).xy * 0.5 + 0.5))).x;
        }
        else
        {
            lightIllum_0 = lightIllum_1;
        }
        int useShadow_0;
        if((light_type) == 3)
        {
            if((omni_shadow_baked) > 0)
            {
                useShadow_0 = 1;
            }
            else
            {
                useShadow_0 = 0;
            }
        }
        else
        {
            if((static_shadow_baked) > 0)
            {
                _S157 = (cast_shadows) > 0;
            }
            else
            {
                _S157 = false;
            }
            if(_S157)
            {
                useShadow_0 = 1;
            }
            else
            {
                useShadow_0 = 0;
            }
        }
        if(useShadow_0 != 0)
        {
            float lightShadow_0;
            if((use_blurred_shadow) > 0)
            {
                lightShadow_0 = (texture((light_shadow_mask), (pass_uv))).x;
            }
            else
            {
                int infiniteLight_0;
                if((light_type) == 0)
                {
                    infiniteLight_0 = 1;
                }
                else
                {
                    infiniteLight_0 = 0;
                }
                if((light_type) == 0)
                {
                    _S157 = (sun_world_static) > 0;
                }
                else
                {
                    _S157 = false;
                }
                if(_S157)
                {
                    ScreenVaryings_0 _S158 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                    float _S159 = sample_sun_world_csm_shadow_0(_S158, fragWorldPos_4, fragWorldNormal_0, toLight_0);
                    lightShadow_0 = _S159;
                }
                else
                {
                    if((light_type) == 3)
                    {
                        ScreenVaryings_0 _S160 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                        float _S161 = sample_omni_shadow_map_0(_S160, fragWorldPos_4, fragWorldNormal_0, toLight_0);
                        lightShadow_0 = _S161;
                    }
                    else
                    {
                        if((light_type) == 0)
                        {
                            ScreenVaryings_0 _S162 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                            float _S163 = sample_sun_csm_shadow_1(_S162, fragWorldPos_4, fragWorldNormal_0, toLight_0);
                            lightShadow_0 = _S163;
                        }
                        else
                        {
                            ScreenVaryings_0 _S164 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                            float _S165 = sample_directional_shadow_0(_S164, fragWorldPos_4, fragWorldNormal_0, toLight_0, infiniteLight_0);
                            lightShadow_0 = _S165;
                        }
                    }
                }
                if((use_dynamic_shadow) > 0)
                {
                    if((light_type) == 0)
                    {
                        _S157 = (sun_world_static) > 0;
                    }
                    else
                    {
                        _S157 = false;
                    }
                    _S157 = !_S157;
                }
                else
                {
                    _S157 = false;
                }
                if(_S157)
                {
                    float dynShadow_0;
                    if((light_type) == 3)
                    {
                        ScreenVaryings_0 _S166 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                        float _S167 = sample_omni_shadow_map_1(_S166, fragWorldPos_4, fragWorldNormal_0, toLight_0);
                        dynShadow_0 = _S167;
                    }
                    else
                    {
                        if((light_type) == 0)
                        {
                            ScreenVaryings_0 _S168 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                            float _S169 = sample_sun_csm_shadow_0(_S168, fragWorldPos_4, fragWorldNormal_0, toLight_0);
                            dynShadow_0 = _S169;
                        }
                        else
                        {
                            ScreenVaryings_0 _S170 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                            float _S171 = sample_directional_shadow_1(_S170, fragWorldPos_4, fragWorldNormal_0, toLight_0, infiniteLight_0);
                            dynShadow_0 = _S171;
                        }
                    }
                    lightShadow_0 = max(lightShadow_0, dynShadow_0);
                }
                else
                {
                }
            }
            lightIllum_0 = max(lightIllum_0 * (1.0 - clamp(lightShadow_0, 0.0, 1.0)), 0.0);
        }
        else
        {
        }
    }
    else
    {
        lightIllum_0 = 0.0;
    }
    pout_0.fragEmission_0 = vec4(emissionColor_0.xyz + light_col_pow.xyz * lightIllum_0, 1.0);
    entryPointParam_main_fragEmission_0 = pout_0.fragEmission_0;
    return;
}

