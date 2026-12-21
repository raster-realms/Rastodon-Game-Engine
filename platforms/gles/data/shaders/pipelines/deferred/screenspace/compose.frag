// made from compose.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D screen_depth;

uniform sampler2D screen_albedo;

uniform sampler2D screen_emission;

uniform sampler2D screen_bloom;

uniform sampler2D sky_cloud_view;

uniform sampler2D sky_cloud_map;

uniform sampler2D sky_equirect;

uniform sampler2D screen_normal;

uniform sampler2D screen_position;

uniform float t;
uniform float dt;
uniform int bloom;
uniform float bloom_intensity;
uniform float exposure;
uniform float gamma;
uniform mat4x4 invViewProj;
uniform int sky_enabled;
uniform int sky_procedural;
uniform vec3 sky_zenith;
uniform vec3 sky_horizon;
uniform vec3 sky_sun;
uniform vec3 sky_sun_dir;
uniform int sky_cloud_mode;
uniform mat4x4 viewProj;
uniform vec3 camPos;
uniform int water_plane;
uniform vec4 water_info;
uniform vec3 water_colour;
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

float unpackDepth_0(vec4 rgba_0)
{
    return rgba_0.x;
}

vec2 skyMapUv_0(vec3 dir_0, float rows_0)
{
    return vec2((atan((dir_0.y),(dir_0.x))) * 0.15915493667125702 + 0.5, clamp(pow(asin(clamp(dir_0.z, 0.0, 1.0)) * 0.63661974668502808, 0.64999997615814209), 0.5 / rows_0, 1.0 - 0.5 / rows_0));
}

struct ScreenVaryings_0
{
    vec4 clip_0;
    vec2 pass_pos_0;
    vec2 pass_uv_0;
};

vec4 skyCloudsAlong_0(ScreenVaryings_0 pin_0, vec3 dir_1, bool here_0)
{
    if((sky_cloud_mode) == 0)
    {
        return vec4(0.0, 0.0, 0.0, 1.0);
    }
    bool _S2;
    if(here_0)
    {
        _S2 = (sky_cloud_mode) == 2;
    }
    else
    {
        _S2 = false;
    }
    if(_S2)
    {
        return (textureLod((sky_cloud_view), (pin_0.pass_uv_0), (0.0)));
    }
    ivec2 _S3 = (textureSize((sky_cloud_map), 0));
    vec4 c_0 = (textureLod((sky_cloud_map), (skyMapUv_0(dir_1, float(_S3.y))), (0.0)));
    float over_0 = smoothstep(-0.019999999552965164, 0.0, dir_1.z);
    return vec4(c_0.xyz * over_0, mix(1.0, c_0.w, over_0));
}

vec3 skyProcedural_0(ScreenVaryings_0 pin_1, vec3 dir_2, bool withSun_0, bool here_1)
{
    vec3 sunDir_0 = normalize(sky_sun_dir);
    float up_0 = clamp(dir_2.z, -1.0, 1.0);
    float h_0 = pow(max(up_0, 0.0), 0.5);
    vec3 _S4 = mix(sky_horizon, sky_zenith, vec3(h_0));
    vec3 col_0;
    if(up_0 < 0.0)
    {
        col_0 = sky_horizon * (1.0 - 0.30000001192092896 * min(- up_0 * 4.0, 1.0));
    }
    else
    {
        col_0 = _S4;
    }
    float _S5 = max(dot(dir_2, sunDir_0), 0.0);
    vec3 col_1 = col_0 + sky_sun * (0.30000001192092896 * pow(_S5, 6.0) + 0.30000001192092896 * pow(_S5, 60.0)) * (1.0 - 0.60000002384185791 * h_0);
    if(withSun_0)
    {
        col_0 = mix(col_1, sky_sun * 1.5 + vec3(0.20000000298023224), vec3(smoothstep(0.99965000152587891, 0.99981999397277832, _S5)));
    }
    else
    {
        col_0 = col_1;
    }
    vec4 clouds_0 = skyCloudsAlong_0(pin_1, dir_2, here_1);
    return clamp(col_0 * clouds_0.w + clouds_0.xyz, vec3(0.0), vec3(1.0));
}

vec3 skyPanorama_0(vec3 dir_3)
{
    return (textureLod((sky_equirect), (vec2((atan((dir_3.y),(dir_3.x))) * 0.15915493667125702 + 0.5, acos(clamp(dir_3.z, -1.0, 1.0)) * 0.31830990314483643)), (0.0))).xyz;
}

vec3 skyIn_0(ScreenVaryings_0 pin_2, vec3 dir_4, bool withSun_1, bool here_2)
{
    if((sky_procedural) == 1)
    {
        vec3 _S6 = skyProcedural_0(pin_2, dir_4, withSun_1, here_2);
        return _S6;
    }
    vec3 _S7;
    if((sky_enabled) == 1)
    {
        _S7 = skyPanorama_0(dir_4);
    }
    else
    {
        _S7 = vec3(0.37000000476837158, 0.40000000596046448, 0.37000000476837158);
    }
    return _S7;
}

vec3 toneMap_0(vec3 hdr_0)
{
    return pow(max(vec3(1.0) - exp(- min(hdr_0, vec3(32.0)) * max(exposure, 0.0)), vec3(0.0)), vec3(1.0 / max(gamma, 0.0099999997764825821)));
}

float read_depth_0(vec2 _S8, float _S9, float _S10)
{
    return 2.0 * _S9 / (_S9 + _S10 - unpackDepth_0((texture((screen_depth), (_S8)))) * (_S10 - _S9));
}

vec3 carReflect_0(ScreenVaryings_0 pin_3, vec3 base_0, vec3 P_0, vec3 N_0, float gloss_0, float lit_0)
{
    vec3 refl_0;
    bool found_0;
    vec3 V_0 = normalize(P_0 - camPos);
    float _S11 = dot(V_0, N_0);
    vec3 _S12;
    if(_S11 > 0.0)
    {
        _S12 = normalize(N_0 - V_0 * _S11 * 1.0199999809265137);
    }
    else
    {
        _S12 = N_0;
    }
    vec3 R_0 = reflect(V_0, _S12);
    vec3 _S13 = skyIn_0(pin_3, R_0, false, false);
    vec3 _S14 = P_0 + _S12 * 0.059999998658895493;
    vec3 ground_0 = sky_horizon * 0.30000001192092896;
    int i_0 = 0;
    vec3 q_0 = _S14;
    float stepLen_0 = 0.11999999731779099;
    for(;;)
    {
        if(i_0 < 40)
        {
        }
        else
        {
            found_0 = false;
            refl_0 = _S13;
            break;
        }
        vec3 q_1 = q_0 + R_0 * stepLen_0;
        vec4 c_1 = (((viewProj) * (vec4(q_1, 1.0))));
        float _S15 = c_1.w;
        if(_S15 <= 0.0099999997764825821)
        {
            found_0 = false;
            refl_0 = _S13;
            break;
        }
        vec2 s_0 = c_1.xy / _S15 * 0.5 + 0.5;
        float _S16 = s_0.x;
        if(_S16 < 0.0)
        {
            found_0 = true;
        }
        else
        {
            found_0 = (s_0.y) < 0.0;
        }
        bool _S17;
        if(found_0)
        {
            _S17 = true;
        }
        else
        {
            _S17 = _S16 > 1.0;
        }
        bool _S18;
        if(_S17)
        {
            _S18 = true;
        }
        else
        {
            _S18 = (s_0.y) > 1.0;
        }
        if(_S18)
        {
            found_0 = false;
            refl_0 = _S13;
            break;
        }
        if((read_depth_0(s_0, 0.10000000149011612, 1000.0)) > 0.99989998340606689)
        {
            stepLen_0 = stepLen_0 * 1.1299999952316284;
            i_0 = i_0 + 1;
            q_0 = q_1;
            continue;
        }
        vec3 seen_0 = (texture((screen_position), (s_0))).xyz;
        float w_0 = (texture((screen_normal), (s_0))).w;
        float dq_0 = length(q_1 - camPos);
        float ds_0 = length(seen_0 - camPos);
        if(w_0 < 1.5)
        {
            refl_0 = toneMap_0((texture((screen_emission), (s_0))).xyz * (texture((screen_albedo), (s_0))).xyz);
        }
        else
        {
            refl_0 = ground_0;
        }
        bool own_0;
        if(w_0 > 2.5)
        {
            own_0 = (length(seen_0 - P_0)) < 0.34999999403953552;
        }
        else
        {
            own_0 = false;
        }
        bool _S19;
        if(!own_0)
        {
            _S19 = ds_0 < dq_0;
        }
        else
        {
            _S19 = false;
        }
        bool _S20;
        if(_S19)
        {
            _S20 = (dq_0 - ds_0) < (stepLen_0 * 1.6000000238418579 + 0.20000000298023224);
        }
        else
        {
            _S20 = false;
        }
        if(_S20)
        {
            vec3 a_0 = q_0;
            vec3 b_0 = q_1;
            int k_0 = 0;
            for(;;)
            {
                if(k_0 < 5)
                {
                }
                else
                {
                    break;
                }
                vec3 m_0 = (a_0 + b_0) * 0.5;
                vec4 mc_0 = (((viewProj) * (vec4(m_0, 1.0))));
                if((length((texture((screen_position), (mc_0.xy / mc_0.w * 0.5 + 0.5))).xyz - camPos)) < (length(m_0 - camPos)))
                {
                    b_0 = m_0;
                }
                else
                {
                    a_0 = m_0;
                }
                k_0 = k_0 + 1;
            }
            vec4 bc_0 = (((viewProj) * (vec4(b_0, 1.0))));
            vec2 s_1 = bc_0.xy / bc_0.w * 0.5 + 0.5;
            vec3 hit_0 = toneMap_0((texture((screen_emission), (s_1))).xyz * (texture((screen_albedo), (s_1))).xyz);
            vec2 _S21 = min(s_1, vec2(1.0) - s_1);
            float keep_0 = smoothstep(0.0, 0.059999998658895493, min(_S21.x, _S21.y)) * (1.0 - float(i_0) / 40.0 * 0.60000002384185791);
            if((R_0.z) < 0.0)
            {
                ground_0 = refl_0;
            }
            else
            {
                ground_0 = _S13;
            }
            vec3 _S22 = mix(ground_0, hit_0, vec3(keep_0));
            vec3 _S23 = refl_0;
            found_0 = true;
            refl_0 = _S22;
            ground_0 = _S23;
            break;
        }
        float stepLen_1 = stepLen_0 * 1.1299999952316284;
        ground_0 = refl_0;
        stepLen_0 = stepLen_1;
        i_0 = i_0 + 1;
        q_0 = q_1;
    }
    if(!found_0)
    {
        refl_0 = mix(refl_0, ground_0, vec3(smoothstep(0.029999999329447746, -0.11999999731779099, R_0.z)));
    }
    return mix(base_0, refl_0, vec3(clamp((mix(0.05000000074505806, 0.11999999731779099, gloss_0) + 0.80000001192092896 * pow(1.0 - clamp(dot(- V_0, _S12), 0.0, 1.0), 4.0)) * gloss_0 * 1.2000000476837158, 0.0, 0.89999997615814209))) + sky_sun * pow(max(dot(R_0, normalize(sky_sun_dir + vec3(0.0, 0.0, 9.9999997473787516e-06))), 0.0), 350.0) * gloss_0 * lit_0 * 1.6000000238418579;
}

vec3 waterReflectAt_0(ScreenVaryings_0 pin_4, vec3 base_1, vec3 P_1, vec3 N_1)
{
    vec3 refl_1;
    vec3 V_1 = normalize(P_1 - camPos);
    vec3 _S24 = reflect(V_1, N_1);
    vec3 R_1 = _S24;
    R_1[2] = abs(_S24.z);
    vec3 _S25 = skyIn_0(pin_4, R_1, true, false);
    vec3 _S26 = P_1 + vec3(0.0, 0.0, 0.029999999329447746);
    int i_1 = 0;
    vec3 q_2 = _S26;
    float stepLen_2 = 0.20000000298023224;
    for(;;)
    {
        if(i_1 < 48)
        {
        }
        else
        {
            refl_1 = _S25;
            break;
        }
        vec3 q_3 = q_2 + R_1 * stepLen_2;
        float stepLen_3 = stepLen_2 * 1.1000000238418579;
        vec4 c_2 = (((viewProj) * (vec4(q_3, 1.0))));
        float _S27 = c_2.w;
        if(_S27 <= 0.0099999997764825821)
        {
            refl_1 = _S25;
            break;
        }
        vec2 s_2 = c_2.xy / _S27 * 0.5 + 0.5;
        float _S28 = s_2.x;
        bool _S29;
        if(_S28 < 0.0)
        {
            _S29 = true;
        }
        else
        {
            _S29 = (s_2.y) < 0.0;
        }
        bool _S30;
        if(_S29)
        {
            _S30 = true;
        }
        else
        {
            _S30 = _S28 > 1.0;
        }
        bool _S31;
        if(_S30)
        {
            _S31 = true;
        }
        else
        {
            _S31 = (s_2.y) > 1.0;
        }
        if(_S31)
        {
            refl_1 = _S25;
            break;
        }
        bool _S32;
        if((abs((texture((screen_normal), (s_2))).w - 2.0)) < 0.5)
        {
            _S32 = true;
        }
        else
        {
            _S32 = (read_depth_0(s_2, 0.10000000149011612, 1000.0)) > 0.99989998340606689;
        }
        if(_S32)
        {
            i_1 = i_1 + 1;
            q_2 = q_3;
            stepLen_2 = stepLen_3;
            continue;
        }
        float dq_1 = length(q_3 - camPos);
        float ds_1 = length((texture((screen_position), (s_2))).xyz - camPos);
        bool _S33;
        if(ds_1 < dq_1)
        {
            _S33 = (dq_1 - ds_1) < (stepLen_3 * 2.5 + 0.40000000596046448);
        }
        else
        {
            _S33 = false;
        }
        if(_S33)
        {
            refl_1 = q_2;
            vec3 b_1 = q_3;
            int k_1 = 0;
            for(;;)
            {
                if(k_1 < 5)
                {
                }
                else
                {
                    break;
                }
                vec3 m_1 = (refl_1 + b_1) * 0.5;
                vec4 mc_1 = (((viewProj) * (vec4(m_1, 1.0))));
                if((length((texture((screen_position), (mc_1.xy / mc_1.w * 0.5 + 0.5))).xyz - camPos)) < (length(m_1 - camPos)))
                {
                    b_1 = m_1;
                }
                else
                {
                    refl_1 = m_1;
                }
                k_1 = k_1 + 1;
            }
            vec4 bc_1 = (((viewProj) * (vec4(b_1, 1.0))));
            vec2 s_3 = bc_1.xy / bc_1.w * 0.5 + 0.5;
            vec2 _S34 = min(s_3, vec2(1.0) - s_3);
            refl_1 = mix(_S25, toneMap_0((texture((screen_emission), (s_3))).xyz * (texture((screen_albedo), (s_3))).xyz), vec3(smoothstep(0.0, 0.079999998211860657, min(_S34.x, _S34.y)) * (1.0 - float(i_1) / 48.0)));
            break;
        }
        i_1 = i_1 + 1;
        q_2 = q_3;
        stepLen_2 = stepLen_3;
    }
    return mix(base_1, refl_1, vec3(mix(0.18000000715255737, 1.0, 0.019999999552965164 + 0.98000001907348633 * pow(1.0 - clamp(dot(- V_1, N_1), 0.0, 1.0), 5.0)))) + sky_sun * pow(max(dot(R_1, normalize(sky_sun_dir)), 0.0), 700.0) * 3.0;
}

vec3 waterReflect_0(ScreenVaryings_0 pin_5, vec3 base_2, vec2 uv_0, vec3 N_2)
{
    vec3 _S35 = waterReflectAt_0(pin_5, base_2, (texture((screen_position), (uv_0))).xyz, N_2);
    return _S35;
}

vec3 viewRayAt_0(vec2 uv_1)
{
    vec2 ndc_0 = uv_1 * 2.0 - 1.0;
    vec4 pNear_0 = (((invViewProj) * (vec4(ndc_0, -1.0, 1.0))));
    vec4 pFar_0 = (((invViewProj) * (vec4(ndc_0, 1.0, 1.0))));
    return normalize(pFar_0.xyz / pFar_0.w - pNear_0.xyz / pNear_0.w);
}

vec3 shownAt_0(vec2 uv_2)
{
    if((read_depth_0(uv_2, 0.10000000149011612, 1000.0)) > 0.99989998340606689)
    {
        return water_colour;
    }
    return toneMap_0((texture((screen_emission), (uv_2))).xyz * (texture((screen_albedo), (uv_2))).xyz);
}

vec2 planeWaves_0(vec2 p_0)
{
    const vec2 _S36 = vec2(0.0);
    const vec3  _S37[4] = vec3[](vec3(0.80000001192092896, 0.60000002384185791, 0.89999997615814209), vec3(-0.5, 0.86000001430511475, 1.2999999523162842), vec3(0.94999998807907104, -0.30000001192092896, 2.0999999046325684), vec3(-0.20000000298023224, -0.98000001907348633, 3.4000000953674316));
    int i_2 = 0;
    vec2 s_4 = _S36;
    for(;;)
    {
        if(i_2 < 4)
        {
        }
        else
        {
            break;
        }
        float k_2 = _S37[i_2].z;
        vec2 _S38 = _S37[i_2].xy;
        vec2 s_5 = s_4 + _S38 * (0.019999999552965164 / k_2 * k_2 * cos(dot(_S38, p_0) * k_2 + t * sqrt(9.8000001907348633 * k_2)));
        i_2 = i_2 + 1;
        s_4 = s_5;
    }
    return s_4;
}

vec3 waterPlane_0(ScreenVaryings_0 pin_6, vec3 col_2, bool sky_0)
{
    vec3 dir_5 = viewRayAt_0(pin_6.pass_uv_0);
    float level_0 = water_info.x;
    bool _S39;
    if((camPos.z) <= level_0)
    {
        _S39 = true;
    }
    else
    {
        _S39 = (dir_5.z) > -9.9999997473787516e-05;
    }
    if(_S39)
    {
        return col_2;
    }
    float tHit_0 = (level_0 - camPos.z) / dir_5.z;
    float tScene_0;
    if(sky_0)
    {
        tScene_0 = 1.0e+09;
    }
    else
    {
        tScene_0 = length((texture((screen_position), (pin_6.pass_uv_0))).xyz - camPos);
    }
    if(tHit_0 >= tScene_0)
    {
        return col_2;
    }
    vec3 P_2 = camPos + dir_5 * tHit_0;
    float _S40 = min(tScene_0 - tHit_0, 200.0);
    ivec2 _S41 = (textureSize((screen_depth), 0));
    vec2 _S42 = vec2(_S41);
    float r_0 = clamp(_S40 * 0.0060000000521540642, 0.0, 0.02500000037252903);
    vec3 seen_1;
    if(sky_0)
    {
        seen_1 = water_colour;
    }
    else
    {
        seen_1 = col_2;
    }
    if(!sky_0)
    {
        _S39 = r_0 > 0.0010000000474974513;
    }
    else
    {
        _S39 = false;
    }
    if(_S39)
    {
        int k_3 = 0;
        seen_1 = col_2;
        for(;;)
        {
            if(k_3 < 8)
            {
            }
            else
            {
                break;
            }
            float a_1 = float(k_3) * 0.7850000262260437 + 0.40000000596046448;
            vec3 sum_0 = seen_1 + shownAt_0(pin_6.pass_uv_0 + vec2(cos(a_1), sin(a_1)) * r_0 * vec2(_S42.y / _S42.x, 1.0));
            k_3 = k_3 + 1;
            seen_1 = sum_0;
        }
        seen_1 = seen_1 / 9.0;
    }
    vec3 surf_0 = waterReflectAt_0(pin_6, mix(seen_1, water_colour, vec3(1.0 - (exp2((- _S40 / max(water_info.y, 0.05000000074505806)))))), P_2, normalize(vec3(- planeWaves_0(P_2.xy), 1.0)));
    return mix(col_2, surf_0, vec3(smoothstep(0.0, 0.039999999105930328, _S40)));
}

vec3 sunGlare_0(ScreenVaryings_0 pin_7, vec3 col_3)
{
    bool _S43;
    if((sky_procedural) != 1)
    {
        _S43 = true;
    }
    else
    {
        _S43 = (dot(sky_sun_dir, sky_sun_dir)) < 9.99999997475242708e-07;
    }
    if(_S43)
    {
        return col_3;
    }
    vec3 sunDir_1 = normalize(sky_sun_dir);
    vec4 c_3 = (((viewProj) * (vec4(camPos + sunDir_1 * 900.0, 1.0))));
    float _S44 = c_3.w;
    if(_S44 <= 0.0)
    {
        return col_3;
    }
    vec2 s_6 = c_3.xy / _S44 * 0.5 + 0.5;
    int k_4 = 0;
    float vis_0 = 0.0;
    for(;;)
    {
        if(k_4 < 9)
        {
        }
        else
        {
            break;
        }
        vec2 _S45;
        if(k_4 == 8)
        {
            _S45 = vec2(0.0);
        }
        else
        {
            float _S46 = float(k_4) * 0.7850000262260437;
            _S45 = vec2(cos(_S46), sin(_S46)) * 0.0099999997764825821;
        }
        vec2 q_4 = s_6 + _S45;
        float _S47 = q_4.x;
        if(_S47 >= 0.0)
        {
            _S43 = (q_4.y) >= 0.0;
        }
        else
        {
            _S43 = false;
        }
        bool _S48;
        if(_S43)
        {
            _S48 = _S47 <= 1.0;
        }
        else
        {
            _S48 = false;
        }
        bool _S49;
        if(_S48)
        {
            _S49 = (q_4.y) <= 1.0;
        }
        else
        {
            _S49 = false;
        }
        bool _S50;
        if(_S49)
        {
            _S50 = (read_depth_0(q_4, 0.10000000149011612, 1000.0)) > 0.99989998340606689;
        }
        else
        {
            _S50 = false;
        }
        if(_S50)
        {
            vis_0 = vis_0 + 0.1111111119389534;
        }
        k_4 = k_4 + 1;
    }
    if(vis_0 <= 0.0)
    {
        return col_3;
    }
    vec4 _S51 = skyCloudsAlong_0(pin_7, sunDir_1, false);
    float vis_1 = vis_0 * _S51.w;
    float grow_0 = pow(max(dot(viewRayAt_0(vec2(0.5)), sunDir_1), 0.0), 6.0);
    ivec2 _S52 = (textureSize((screen_depth), 0));
    vec2 _S53 = vec2(_S52);
    vec2 d_0 = (pin_7.pass_uv_0 - s_6) * vec2(_S53.x / _S53.y, 1.0);
    float _S54 = - length(d_0);
    return min(col_3 + sky_sun * (vis_1 * (exp(_S54 * mix(16.0, 6.0, grow_0)) * (0.30000001192092896 + 0.69999998807907104 * grow_0) + exp(_S54 * 2.0) * grow_0 * 0.5 + pow(abs(cos((atan((d_0.y),(d_0.x))) * 6.0 + 0.30000001192092896)), 24.0) * exp(_S54 * 4.0) * grow_0 * 0.30000001192092896)), vec3(1.0));
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_pos;

in vec2 pass_uv;

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    bool drawSky_0 = (read_depth_0(pass_uv, 0.10000000149011612, 1000.0)) > 0.99989998340606689;
    vec3 colAlbedo_0 = (texture((screen_albedo), (pass_uv))).xyz;
    vec3 colEmission_0 = (texture((screen_emission), (pass_uv))).xyz;
    vec3 hdrColor_0 = colEmission_0 * colAlbedo_0;
    vec3 hdrColor_1;
    if((bloom) == 1)
    {
        hdrColor_1 = hdrColor_0 + (texture((screen_bloom), (pass_uv))).xyz * bloom_intensity;
    }
    else
    {
        hdrColor_1 = hdrColor_0;
    }
    vec3 mapped_0 = pow(max(vec3(1.0) - exp(- min(hdrColor_1, vec3(32.0)) * max(exposure, 0.0)), vec3(0.0)), vec3(1.0 / max(gamma, 0.0099999997764825821)));
    vec3 outColor_0;
    if(drawSky_0)
    {
        vec2 ndc_1 = pass_uv * 2.0 - 1.0;
        vec4 pNear_1 = (((invViewProj) * (vec4(ndc_1, -1.0, 1.0))));
        vec4 pFar_1 = (((invViewProj) * (vec4(ndc_1, 1.0, 1.0))));
        ScreenVaryings_0 _S55 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
        vec3 _S56 = skyIn_0(_S55, normalize(pFar_1.xyz / pFar_1.w - pNear_1.xyz / pNear_1.w), true, true);
        outColor_0 = _S56;
    }
    else
    {
        vec4 nb_0 = (texture((screen_normal), (pass_uv)));
        float _S57 = nb_0.w;
        if(_S57 < -0.5)
        {
            outColor_0 = colAlbedo_0;
        }
        else
        {
            if(_S57 > 2.5)
            {
                ScreenVaryings_0 _S58 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                vec3 _S59 = carReflect_0(_S58, mapped_0, (texture((screen_position), (pass_uv))).xyz, normalize(nb_0.xyz), clamp(_S57 - 3.0, 0.0, 1.0), smoothstep(0.40000000596046448, 1.0, max(colEmission_0.x, max(colEmission_0.y, colEmission_0.z))));
                outColor_0 = _S59;
            }
            else
            {
                if(_S57 > 1.5)
                {
                    ScreenVaryings_0 _S60 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
                    vec3 _S61 = waterReflect_0(_S60, mapped_0, pass_uv, normalize(nb_0.xyz));
                    outColor_0 = _S61;
                }
                else
                {
                    outColor_0 = mapped_0;
                }
            }
        }
    }
    if((water_plane) == 1)
    {
        ScreenVaryings_0 _S62 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
        vec3 _S63 = waterPlane_0(_S62, outColor_0, drawSky_0);
        outColor_0 = _S63;
    }
    ScreenVaryings_0 _S64 = ScreenVaryings_0(gl_FragCoord, pass_pos, pass_uv);
    vec3 outColor_1 = sunGlare_0(_S64, outColor_0);
    pout_0.fragColor_0 = vec4(outColor_1, 1.0);
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

