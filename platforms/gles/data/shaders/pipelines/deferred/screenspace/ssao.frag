// made from ssao.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D screen_depth;

uniform sampler2D screen_emission;

uniform sampler2D screen_position;

uniform sampler2D screen_normal;

uniform sampler2D screen_albedo;

uniform sampler3D gi_probe_sh_volume;

uniform vec3 gi_probe_bounds_min;
uniform vec3 gi_probe_bounds_max;
uniform vec3 gi_probe_dims;
uniform int gi_probe_enabled;
uniform int gi_probe_debug_show;
uniform float gi_energy_multiplier;
uniform float gi_reflection_mix;
uniform int gi_cascade_count;
uniform float gi_probe_tex_depth;
uniform vec4 gi_cascade_z_offsets;
uniform float hbao_radius;
uniform float hbao_bias;
uniform float hbao_intensity;
uniform float hbao_contrast;
uniform float gi_ssao_mix;
uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
uniform vec3 view_cam_pos;
uniform float t;
uniform float dt;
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

float interleaved_gradient_noise_0(vec2 fragCoord_0)
{
    return fract(52.982917785644531 * fract(dot(fragCoord_0, vec2(0.067110560834407806, 0.0058371499180793762))));
}

float falloff_0(float distSq_0, float radiusSq_0)
{
    return clamp(1.0 - distSq_0 / max(radiusSq_0, 9.99999997475242708e-07), 0.0, 1.0);
}

float hbao_direction_0(vec2 uv_0, vec2 dir_0, float jitter_0, vec3 originVS_0, vec3 normalVS_0, vec2 stepUV_0, float radiusSq_1, float bias_0)
{
    float maxContribution_0 = 0.0;
    int s_0 = 1;
    for(;;)
    {
        if(s_0 <= 5)
        {
        }
        else
        {
            break;
        }
        vec2 sampleUV_0 = uv_0 + dir_0 * stepUV_0 * ((float(s_0) + jitter_0 * 0.5) / 5.0);
        float _S2 = sampleUV_0.x;
        bool _S3;
        if(_S2 < 0.0)
        {
            _S3 = true;
        }
        else
        {
            _S3 = _S2 > 1.0;
        }
        bool _S4;
        if(_S3)
        {
            _S4 = true;
        }
        else
        {
            _S4 = (sampleUV_0.y) < 0.0;
        }
        bool _S5;
        if(_S4)
        {
            _S5 = true;
        }
        else
        {
            _S5 = (sampleUV_0.y) > 1.0;
        }
        if(_S5)
        {
            break;
        }
        vec4 sampleTex_0 = (texture((screen_position), (sampleUV_0)));
        if((sampleTex_0.w) < 0.5)
        {
            s_0 = s_0 + 1;
            continue;
        }
        vec3 H_0 = (((viewMatrix) * (vec4(sampleTex_0.xyz, 1.0)))).xyz - originVS_0;
        float distSq_1 = dot(H_0, H_0);
        bool _S6;
        if(distSq_1 < 9.99999997475242708e-07)
        {
            _S6 = true;
        }
        else
        {
            _S6 = distSq_1 > radiusSq_1;
        }
        if(_S6)
        {
            s_0 = s_0 + 1;
            continue;
        }
        float contrib_0 = max(dot(normalVS_0, H_0) * (inversesqrt((distSq_1))) - bias_0, 0.0) * falloff_0(distSq_1, radiusSq_1);
        float maxContribution_1;
        if(contrib_0 > maxContribution_0)
        {
            maxContribution_1 = contrib_0;
        }
        else
        {
            maxContribution_1 = maxContribution_0;
        }
        maxContribution_0 = maxContribution_1;
        s_0 = s_0 + 1;
    }
    return maxContribution_0;
}

float gi_smooth01_0(float t_0)
{
    return t_0 * t_0 * (3.0 - 2.0 * t_0);
}

vec3 gi_probe_sh_uvw_rc_0(vec3 probeIdx_0, int coeff_0, vec3 texDimsXY_0, float zBase_0, float texDepthZ_0)
{
    return vec3((probeIdx_0.x + 0.5) / texDimsXY_0.x, (probeIdx_0.y + 0.5) / texDimsXY_0.y, (zBase_0 + floor(probeIdx_0.z) * 9.0 + float(coeff_0) + 0.5) / texDepthZ_0);
}

float gi_sh_basis_0(int i_0, vec3 d_0)
{
    float x_0 = d_0.x;
    float y_0 = d_0.y;
    float z_0 = d_0.z;
    if(i_0 == 0)
    {
        return 0.28209498524665833;
    }
    if(i_0 == 1)
    {
        return 0.48860299587249756 * y_0;
    }
    if(i_0 == 2)
    {
        return 0.48860299587249756 * z_0;
    }
    if(i_0 == 3)
    {
        return 0.48860299587249756 * x_0;
    }
    if(i_0 == 4)
    {
        return 1.0925480127334595 * x_0 * y_0;
    }
    if(i_0 == 5)
    {
        return 1.0925480127334595 * y_0 * z_0;
    }
    if(i_0 == 6)
    {
        return 0.31539198756217957 * (3.0 * z_0 * z_0 - 1.0);
    }
    if(i_0 == 7)
    {
        return 1.0925480127334595 * x_0 * z_0;
    }
    return 0.54627400636672974 * (x_0 * x_0 - y_0 * y_0);
}

vec3 gi_eval_sh9_0(vec3  shCoeffs_0[9], vec3 n_0)
{
    vec3 _S7 = normalize(n_0);
    const vec3 _S8 = vec3(0.0);
    int i_1 = 0;
    vec3 acc_0 = _S8;
    for(;;)
    {
        if(i_1 < 9)
        {
        }
        else
        {
            break;
        }
        vec3 acc_1 = acc_0 + shCoeffs_0[i_1] * gi_sh_basis_0(i_1, _S7);
        i_1 = i_1 + 1;
        acc_0 = acc_1;
    }
    return max(acc_0, _S8);
}

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_uv;

bool gi_fetch_sh_coeffs_cascade_0(vec3 _S9, vec3 _S10, vec3 _S11, vec3 _S12, float _S13, int _S14, float  _S15[4], out vec3  _S16[9])
{
    vec3 ext_0 = _S11 - _S10;
    const vec3 _S17 = vec3(0.0);
    int c_0;
    if((any(bvec3((lessThanEqual(ext_0,_S17))))))
    {
        c_0 = 0;
        for(;;)
        {
            if(c_0 < 9)
            {
            }
            else
            {
                break;
            }
            _S16[c_0] = _S17;
            c_0 = c_0 + 1;
        }
        return false;
    }
    vec3 _S18 = max(floor(_S12 / (exp2((float(_S14))))), vec3(1.0));
    vec3 _S19 = vec3(_S12.x, _S12.y, _S13);
    vec3 gridPos_0 = (_S9 - _S10) / ext_0 * _S18 - vec3(0.5);
    vec3 baseProbe_0 = floor(gridPos_0);
    vec3 alpha_0 = gridPos_0 - baseProbe_0;
    float _S20 = gi_smooth01_0(alpha_0.x);
    float _S21 = gi_smooth01_0(alpha_0.y);
    float _S22 = gi_smooth01_0(alpha_0.z);
    c_0 = 0;
    for(;;)
    {
        if(c_0 < 9)
        {
        }
        else
        {
            break;
        }
        _S16[c_0] = _S17;
        c_0 = c_0 + 1;
    }
    int i_2 = 0;
    float wSum_0 = 0.0;
    for(;;)
    {
        if(i_2 < 8)
        {
        }
        else
        {
            break;
        }
        int _S23 = i_2 & 1;
        int _S24 = (i_2 >> 1) & 1;
        int _S25 = (i_2 >> 2) & 1;
        vec3 probeIdx_1 = baseProbe_0 + vec3(float(_S23), float(_S24), float(_S25));
        bool _S26;
        if((any(bvec3((lessThan(probeIdx_1,_S17))))))
        {
            _S26 = true;
        }
        else
        {
            _S26 = (any(bvec3((greaterThanEqual(probeIdx_1,_S18)))));
        }
        if(_S26)
        {
            i_2 = i_2 + 1;
            continue;
        }
        float wx_0;
        if(_S23 != 0)
        {
            wx_0 = _S20;
        }
        else
        {
            wx_0 = 1.0 - _S20;
        }
        float wy_0;
        if(_S24 != 0)
        {
            wy_0 = _S21;
        }
        else
        {
            wy_0 = 1.0 - _S21;
        }
        float wz_0;
        if(_S25 != 0)
        {
            wz_0 = _S22;
        }
        else
        {
            wz_0 = 1.0 - _S22;
        }
        float w_0 = wx_0 * wy_0 * wz_0;
        c_0 = 0;
        for(;;)
        {
            if(c_0 < 9)
            {
            }
            else
            {
                break;
            }
            _S16[c_0] = _S16[c_0] + (texture((gi_probe_sh_volume), (clamp(gi_probe_sh_uvw_rc_0(probeIdx_1, c_0, _S19, _S15[_S14], _S13), vec3(9.9999997473787516e-05), vec3(0.99989998340606689))))).xyz * w_0;
            c_0 = c_0 + 1;
        }
        wSum_0 = wSum_0 + w_0;
        i_2 = i_2 + 1;
    }
    if(wSum_0 <= 0.0)
    {
        return false;
    }
    c_0 = 0;
    for(;;)
    {
        if(c_0 < 9)
        {
        }
        else
        {
            break;
        }
        _S16[c_0] = _S16[c_0] / wSum_0;
        c_0 = c_0 + 1;
    }
    return true;
}

vec3 gi_sample_radiance_cascades_0(vec3 _S27, vec3 _S28, vec3 _S29, vec3 _S30, vec3 _S31, float _S32, int _S33, float  _S34[4], float _S35, vec3 _S36)
{
    vec3  shCoeffs_1[9];
    bool _S37 = gi_fetch_sh_coeffs_cascade_0(_S27, _S29, _S30, _S31, _S32, 0, _S34, shCoeffs_1);
    if(!_S37)
    {
        return vec3(0.0);
    }
    int coarseCi_0 = _S33 - 1;
    if(_S33 > 1)
    {
        float cellSize_0 = length((_S30 - _S29) / max(_S31, vec3(1.0)));
        float coarseT_0 = smoothstep(cellSize_0 * 8.0, cellSize_0 * 32.0, length(_S36 - _S27));
        vec3  shCoarse_0[9];
        bool _S38;
        if(coarseT_0 > 0.0010000000474974513)
        {
            bool _S39 = gi_fetch_sh_coeffs_cascade_0(_S27, _S29, _S30, _S31, _S32, coarseCi_0, _S34, shCoarse_0);
            _S38 = _S39;
        }
        else
        {
            _S38 = false;
        }
        if(_S38)
        {
            int c_1 = 0;
            for(;;)
            {
                if(c_1 < 9)
                {
                }
                else
                {
                    break;
                }
                shCoeffs_1[c_1] = mix(shCoeffs_1[c_1], shCoarse_0[c_1], vec3(coarseT_0));
                c_1 = c_1 + 1;
            }
        }
    }
    vec3 N_0 = normalize(_S28);
    vec3 diffuse_0 = gi_eval_sh9_0(shCoeffs_1, N_0);
    float reflMix_0 = clamp(_S35, 0.0, 1.0);
    if(reflMix_0 <= 9.9999997473787516e-05)
    {
        return diffuse_0;
    }
    return mix(diffuse_0, gi_eval_sh9_0(shCoeffs_1, reflect(- normalize(_S36 - _S27), N_0)), vec3(reflMix_0));
}

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    vec3 emissionColor_0 = (texture((screen_emission), (pass_uv))).xyz;
    if(((texture((screen_depth), (pass_uv))).x) >= 0.99989998340606689)
    {
        pout_0.fragColor_0 = vec4(emissionColor_0, 1.0);
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    vec4 posTex_0 = (texture((screen_position), (pass_uv)));
    vec3 worldPos_0 = posTex_0.xyz;
    bool skipAO_0 = (posTex_0.w) < 0.5;
    vec3 worldNormal_0 = normalize((texture((screen_normal), (pass_uv))).xyz);
    vec3 albedo_0 = (texture((screen_albedo), (pass_uv))).xyz;
    vec3 originVS_1 = (((viewMatrix) * (vec4(worldPos_0, 1.0)))).xyz;
    vec3 _S40 = normalize((((viewMatrix) * (vec4(worldNormal_0, 0.0)))).xyz);
    float _S41 = max(- originVS_1.z, 0.0010000000474974513);
    ivec2 _S42 = (textureSize((screen_position), 0));
    vec2 _S43 = vec2(_S42);
    vec2 fragCoord_1 = pass_uv * _S43;
    float _S44 = max(hbao_radius, 0.0);
    float _S45 = _S44 * _S44;
    float _S46 = min(_S44 * 0.60000002384185791 * projectionMatrix[0][0] / _S41, 0.14000000059604645);
    bool _S47;
    if(!skipAO_0)
    {
        _S47 = _S44 > 9.9999997473787516e-05;
    }
    else
    {
        _S47 = false;
    }
    if(_S47)
    {
        _S47 = (_S46 * _S43.x) >= 1.2000000476837158;
    }
    else
    {
        _S47 = false;
    }
    float ao_0;
    if(_S47)
    {
        vec2 _S48 = vec2(_S46);
        float _S49 = interleaved_gradient_noise_0(fragCoord_1);
        float _S50 = interleaved_gradient_noise_0(fragCoord_1 + vec2(11.0, 17.0));
        int d_1 = 0;
        ao_0 = 0.0;
        for(;;)
        {
            if(d_1 < 8)
            {
            }
            else
            {
                break;
            }
            float angle_0 = (float(d_1) + _S49) * 0.78539818525314331;
            float ao_1 = ao_0 + hbao_direction_0(pass_uv, vec2(cos(angle_0), sin(angle_0)), _S50, originVS_1, _S40, _S48, _S45, hbao_bias);
            d_1 = d_1 + 1;
            ao_0 = ao_1;
        }
        ao_0 = 1.0 - pow(1.0 - clamp(ao_0 / 8.0 * hbao_intensity, 0.0, 1.0), max(hbao_contrast, 9.9999997473787516e-05));
    }
    else
    {
        ao_0 = 0.0;
    }
    float occlusion_0 = 1.0 - ao_0;
    vec3 ambientTerm_0 = albedo_0 * 0.029999999329447746;
    const vec3 _S51 = vec3(0.0);
    vec3 _S52 = max(emissionColor_0 - ambientTerm_0, _S51);
    vec3 gi_0;
    if((gi_probe_enabled) != 0)
    {
        float  zOff_0[4] = float[](gi_cascade_z_offsets.x, gi_cascade_z_offsets.y, gi_cascade_z_offsets.z, gi_cascade_z_offsets.w);
        gi_0 = gi_sample_radiance_cascades_0(worldPos_0, worldNormal_0, gi_probe_bounds_min, gi_probe_bounds_max, gi_probe_dims, gi_probe_tex_depth, gi_cascade_count, zOff_0, gi_reflection_mix, view_cam_pos) * gi_energy_multiplier * albedo_0 * mix(1.0, occlusion_0, clamp(gi_ssao_mix, 0.0, 1.0));
    }
    else
    {
        gi_0 = _S51;
    }
    if((gi_probe_debug_show) == 1)
    {
        pout_0.fragColor_0 = vec4(gi_0, 1.0);
        entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
        return;
    }
    pout_0.fragColor_0 = vec4(_S52 * occlusion_0 + ambientTerm_0 * occlusion_0 + gi_0, 1.0);
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

