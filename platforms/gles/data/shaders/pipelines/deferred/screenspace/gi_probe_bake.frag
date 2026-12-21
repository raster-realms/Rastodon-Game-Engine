// made from gi_probe_bake.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D light_shadowmap;

uniform ivec2 volume_size;
uniform int volume_slice;
uniform int sh_coeff;
uniform int bake_pass;
uniform mat4x4 view_matrix;
uniform vec3 bounds_min;
uniform vec3 bounds_max;
uniform vec3 probe_dims;
uniform vec3 sun_light_dir;
uniform vec4 sun_color_intensity;
uniform int sun_enabled;
uniform int sun_cast_shadows;
uniform int sun_cascade_count;
uniform vec4 sun_cascade_splits;
uniform mat4x4  sun_cascade_projview[4];
uniform vec3 light_pos;
uniform vec4 light_col_pow;
uniform float light_range;
uniform float spot_cos_half;
uniform vec3 light_spot_dir;
uniform int light_type;
uniform int light_cast_shadows;
uniform int light_static_shadow_baked;
uniform int light_omni_shadow_baked;
uniform mat4x4 light_projview;
uniform mat4x4  light_omni_projview[6];
uniform vec3 sky_color;
uniform vec3 ground_color;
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

float slope_scaled_bias_0(vec3 N_0, vec3 L_0, float minBias_0, float maxBias_0)
{
    float ndl_0 = clamp(dot(N_0, L_0), 0.0, 1.0);
    return clamp(minBias_0 + maxBias_0 * (sqrt(max(1.0 - ndl_0 * ndl_0, 0.0)) / max(ndl_0, 0.10000000149011612)), minBias_0, maxBias_0 * 2.0);
}

float sample_sun_shadow_0(vec3 worldPos_0, vec3 toLight_0)
{
    vec4 lsp_0 = (((sun_cascade_projview[0]) * (vec4(worldPos_0, 1.0))));
    float _S2 = lsp_0.w;
    if((abs(_S2)) < 9.99999993922529029e-09)
    {
        return 0.0;
    }
    vec3 ls_0 = lsp_0.xyz / _S2;
    bool _S3;
    if((any(bvec3((lessThan(ls_0,vec3(-1.0)))))))
    {
        _S3 = true;
    }
    else
    {
        _S3 = (any(bvec3((greaterThan(ls_0,vec3(1.0))))));
    }
    if(_S3)
    {
        return 0.0;
    }
    vec3 ndc_0 = ls_0 * 0.5 + 0.5;
    float _S4;
    if((ndc_0.z - slope_scaled_bias_0(toLight_0, toLight_0, 5.999999848427251e-05, 0.00018000000272877514)) > ((texture((light_shadowmap), (ndc_0.xy))).x))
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

float sample_omni_shadow_0(vec3 worldPos_1, vec3 toLight_1)
{
    vec3 toFrag_0 = worldPos_1 - light_pos;
    float dist_0 = length(toFrag_0);
    bool _S9;
    if(dist_0 > (light_range))
    {
        _S9 = true;
    }
    else
    {
        _S9 = dist_0 < 9.9999997473787516e-05;
    }
    if(_S9)
    {
        return 0.0;
    }
    int face_0 = select_omni_face_0(toFrag_0 / dist_0);
    vec4 lsp_1 = (((light_omni_projview[face_0]) * (vec4(worldPos_1, 1.0))));
    float _S10 = lsp_1.w;
    if((abs(_S10)) < 9.99999993922529029e-09)
    {
        return 0.0;
    }
    vec3 ls_1 = lsp_1.xyz / _S10;
    if((any(bvec3((lessThan(ls_1,vec3(-1.0)))))))
    {
        _S9 = true;
    }
    else
    {
        _S9 = (any(bvec3((greaterThan(ls_1,vec3(1.0))))));
    }
    if(_S9)
    {
        return 0.0;
    }
    vec3 ndc_1 = ls_1 * 0.5 + 0.5;
    float _S11;
    if((ndc_1.z - slope_scaled_bias_0(toLight_1, toLight_1, 2.9999999242136255e-05, 0.00030000001424923539)) > ((texture((light_shadowmap), (vec2((float(face_0) + ndc_1.x) / 6.0, ndc_1.y)))).x))
    {
        _S11 = 1.0;
    }
    else
    {
        _S11 = 0.0;
    }
    return _S11;
}

float sample_directional_shadow_0(vec3 worldPos_2, vec3 toLight_2, bool infiniteLight_0)
{
    vec4 lsp_2 = (((light_projview) * (vec4(worldPos_2, 1.0))));
    float _S12 = lsp_2.w;
    float _S13;
    if((abs(_S12)) < 9.99999993922529029e-09)
    {
        if(infiniteLight_0)
        {
            _S13 = 0.0;
        }
        else
        {
            _S13 = 1.0;
        }
        return _S13;
    }
    vec3 ls_2 = lsp_2.xyz / _S12;
    bool _S14;
    if((any(bvec3((lessThan(ls_2,vec3(-1.0)))))))
    {
        _S14 = true;
    }
    else
    {
        _S14 = (any(bvec3((greaterThan(ls_2,vec3(1.0))))));
    }
    if(_S14)
    {
        if(infiniteLight_0)
        {
            _S13 = 0.0;
        }
        else
        {
            _S13 = 1.0;
        }
        return _S13;
    }
    vec3 ndc_2 = ls_2 * 0.5 + 0.5;
    if((ndc_2.z - slope_scaled_bias_0(toLight_2, toLight_2, 4.9999998736893758e-05, 0.00039999998989515007)) > ((texture((light_shadowmap), (ndc_2.xy))).x))
    {
        _S13 = 1.0;
    }
    else
    {
        _S13 = 0.0;
    }
    return _S13;
}

float light_shadow_at_0(vec3 probePos_0, vec3 toLight_3)
{
    if((light_cast_shadows) == 0)
    {
        return 0.0;
    }
    if((light_type) == 0)
    {
        if((sun_cast_shadows) == 0)
        {
            return 0.0;
        }
        return sample_sun_shadow_0(probePos_0, toLight_3);
    }
    if((light_type) == 3)
    {
        if((light_omni_shadow_baked) == 0)
        {
            return 0.0;
        }
        return sample_omni_shadow_0(probePos_0, toLight_3);
    }
    if((light_static_shadow_baked) == 0)
    {
        return 0.0;
    }
    return sample_directional_shadow_0(probePos_0, toLight_3, false);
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

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

in vec2 pass_uv;

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    ivec2 _S15 = ivec2(pass_uv * vec2(volume_size));
    if((any(bvec2((greaterThanEqual(_S15,volume_size))))))
    {
        discard;
    }
    vec3 probePos_1 = bounds_min + (bounds_max - bounds_min) / max(probe_dims, vec3(1.0)) * (vec3(float(_S15.x), float(_S15.y), float(volume_slice)) + 0.5);
    const vec3 _S16 = vec3(0.0);
    bool _S17;
    vec3 accum_0;
    if((bake_pass) == 1)
    {
        if((sun_enabled) != 0)
        {
            _S17 = (sun_color_intensity.w) > 0.0;
        }
        else
        {
            _S17 = false;
        }
        if(_S17)
        {
            accum_0 = sun_color_intensity.xyz * (sun_color_intensity.w * (1.0 - light_shadow_at_0(probePos_1, sun_light_dir))) * gi_sh_basis_0(sh_coeff, sun_light_dir);
        }
        else
        {
            accum_0 = _S16;
        }
    }
    else
    {
        if((bake_pass) == 2)
        {
            float power_0 = light_col_pow.w;
            if(power_0 > 0.0)
            {
                _S17 = (light_range) > 0.0;
            }
            else
            {
                _S17 = false;
            }
            if(_S17)
            {
                vec3 toLight_4 = light_pos - probePos_1;
                float ldist_0 = length(toLight_4);
                if(ldist_0 > 9.9999997473787516e-05)
                {
                    _S17 = ldist_0 < (light_range);
                }
                else
                {
                    _S17 = false;
                }
                if(_S17)
                {
                    vec3 toLight_5 = toLight_4 / ldist_0;
                    float distNorm_0 = ldist_0 / light_range;
                    float distAtten_0 = 1.0 - distNorm_0 * distNorm_0;
                    float spotFactor_0;
                    if((light_type) == 2)
                    {
                        spotFactor_0 = clamp((dot(- toLight_5, normalize(light_spot_dir)) - spot_cos_half) / max(1.0 - spot_cos_half, 9.9999997473787516e-05), 0.0, 1.0);
                    }
                    else
                    {
                        spotFactor_0 = 1.0;
                    }
                    if(spotFactor_0 > 0.0)
                    {
                        _S17 = distAtten_0 > 0.0;
                    }
                    else
                    {
                        _S17 = false;
                    }
                    if(_S17)
                    {
                        accum_0 = light_col_pow.xyz * (power_0 * distAtten_0 * spotFactor_0 * (1.0 - light_shadow_at_0(probePos_1, toLight_5))) * gi_sh_basis_0(sh_coeff, toLight_5);
                    }
                    else
                    {
                        accum_0 = _S16;
                    }
                }
                else
                {
                    accum_0 = _S16;
                }
            }
            else
            {
                accum_0 = _S16;
            }
        }
        else
        {
            accum_0 = _S16;
        }
    }
    if((dot(accum_0, accum_0)) <= 9.999999960041972e-13)
    {
        discard;
    }
    pout_0.fragColor_0 = vec4(accum_0, 1.0);
    entryPointParam_main_fragColor_0 = pout_0.fragColor_0;
    return;
}

