// made from m3d.frag.slang by shader_tool, change that one
// knows: MATERIAL_PREVIEW_PASS
uniform sampler2D texture0;

uniform sampler2D map_D;

uniform sampler2D map_Ke;

uniform sampler2D map_N;

uniform sampler2D map_Km;

uniform sampler2D map_Pr;

uniform sampler2D map_Pm;

uniform vec4 m3d_maps;
uniform vec4 m3d_maps_pbr;
uniform vec3 offset0;
uniform vec3 scale0;
uniform vec4 Kd;
uniform vec4 Ke;
uniform float Km;
uniform float d;
uniform float Pr;
uniform float Pm;
struct SurfaceTargets_0
{
    vec4 fragDiffColor_0;
    vec4 fragPosition_0;
    vec4 fragNormal_0;
    vec4 fragEmission_0;
};

SurfaceTargets_0 SurfaceTargets_x24init_0(vec4 fragDiffColor_1, vec4 fragPosition_1, vec4 fragNormal_1, vec4 fragEmission_1)
{
    SurfaceTargets_0 _S1;
    _S1.fragDiffColor_0 = fragDiffColor_1;
    _S1.fragPosition_0 = fragPosition_1;
    _S1.fragNormal_0 = fragNormal_1;
    _S1.fragEmission_0 = fragEmission_1;
    return _S1;
}

bool isGrey_0(vec3 c_0)
{
    float _S2 = c_0.y;
    bool _S3;
    if(_S2 == 0.0)
    {
        _S3 = (c_0.z) == 0.0;
    }
    else
    {
        _S3 = false;
    }
    if(_S3)
    {
        _S3 = true;
    }
    else
    {
        if((abs(c_0.x - _S2)) < 0.029999999329447746)
        {
            _S3 = (abs(_S2 - c_0.z)) < 0.029999999329447746;
        }
        else
        {
            _S3 = false;
        }
    }
    return _S3;
}

struct MeshVaryings_0
{
    vec4 clip_0;
    vec3 pass_world_pos_0;
    vec3 pass_screen_pos_0;
    vec3 pass_world_normal_0;
    vec3 pass_world_tangent_0;
    vec3 pass_world_bitangent_0;
    vec2 pass_tex_coord_0;
};

float pointOrder_0(MeshVaryings_0 pin_0)
{
    ivec2 p_0 = ivec2(pin_0.clip_0.xy) & 3;
    int _S4 = p_0.y;
    int _S5 = (p_0.x) ^ _S4;
    return (float((_S5 & 1) * 8 + (_S4 & 1) * 4 + ((_S5 >> 1) & 1) * 2 + ((_S4 >> 1) & 1)) + 0.5) / 16.0;
}

vec3 toWorld_0(MeshVaryings_0 pin_1, vec3 n_0, vec3 N_0, vec2 uv_0)
{
    vec3 px_0 = dFdx(pin_1.pass_world_pos_0);
    vec3 py_0 = dFdy(pin_1.pass_world_pos_0);
    vec2 ux_0 = dFdx(uv_0);
    vec2 uy_0 = dFdy(uv_0);
    float _S6 = ux_0.x;
    float _S7 = uy_0.y;
    float _S8 = ux_0.y;
    float _S9 = uy_0.x;
    if((abs(_S6 * _S7 - _S8 * _S9)) <= (0.0099999997764825821 * length(ux_0) * length(uy_0)))
    {
        return N_0;
    }
    vec3 a_0 = cross(py_0, N_0);
    vec3 b_0 = cross(N_0, px_0);
    vec3 T_0 = a_0 * _S6 + b_0 * _S9;
    vec3 B_0 = a_0 * _S8 + b_0 * _S7;
    float _S10 = max(dot(T_0, T_0), dot(B_0, B_0));
    if(_S10 <= 0.0)
    {
        return N_0;
    }
    return normalize((T_0 * n_0.x + B_0 * n_0.y) * (inversesqrt((_S10))) + N_0 * n_0.z);
}

layout(location = 0) out vec4 entryPointParam_main_fragDiffColor_0;

layout(location = 1) out vec4 entryPointParam_main_fragPosition_0;

layout(location = 2) out vec4 entryPointParam_main_fragNormal_0;

layout(location = 3) out vec4 entryPointParam_main_fragEmission_0;

in vec3 pass_world_pos;

in vec3 pass_screen_pos;

in vec3 pass_world_normal;

in vec3 pass_world_tangent;

in vec3 pass_world_bitangent;

in vec2 pass_tex_coord;

vec3 pictureNormal_0(vec2 _S11)
{
    vec3 whole_0 = (textureLod((map_N), (_S11), (20.0))).xyz;
    float _S12 = whole_0.z;
    bool _S13;
    if(_S12 > 0.60000002384185791)
    {
        _S13 = _S12 > (whole_0.x + 0.15000000596046448);
    }
    else
    {
        _S13 = false;
    }
    if(_S13)
    {
        _S13 = _S12 > (whole_0.y + 0.15000000596046448);
    }
    else
    {
        _S13 = false;
    }
    if(_S13)
    {
        return (texture((map_N), (_S11))).xyz * 2.0 - 1.0;
    }
    vec3 grey_0;
    if(isGrey_0(whole_0))
    {
        grey_0 = vec3(1.0, 0.0, 0.0);
    }
    else
    {
        grey_0 = vec3(0.30000001192092896, 0.60000002384185791, 0.10000000149011612);
    }
    ivec2 _S14 = (textureSize((map_N), 0));
    vec2 px_1 = 1.0 / vec2(_S14);
    vec2 _S15 = vec2(px_1.x, 0.0);
    vec2 _S16 = vec2(0.0, px_1.y);
    return vec3(- dot((texture((map_N), (_S11 + _S15))).xyz - (texture((map_N), (_S11 - _S15))).xyz, grey_0) * 2.0, - dot((texture((map_N), (_S11 - _S16))).xyz - (texture((map_N), (_S11 + _S16))).xyz, grey_0) * 2.0, 1.0);
}

vec3 pictureNormal_1(vec2 _S17)
{
    vec3 whole_1 = (textureLod((map_Km), (_S17), (20.0))).xyz;
    float _S18 = whole_1.z;
    bool _S19;
    if(_S18 > 0.60000002384185791)
    {
        _S19 = _S18 > (whole_1.x + 0.15000000596046448);
    }
    else
    {
        _S19 = false;
    }
    if(_S19)
    {
        _S19 = _S18 > (whole_1.y + 0.15000000596046448);
    }
    else
    {
        _S19 = false;
    }
    if(_S19)
    {
        return (texture((map_Km), (_S17))).xyz * 2.0 - 1.0;
    }
    vec3 grey_1;
    if(isGrey_0(whole_1))
    {
        grey_1 = vec3(1.0, 0.0, 0.0);
    }
    else
    {
        grey_1 = vec3(0.30000001192092896, 0.60000002384185791, 0.10000000149011612);
    }
    ivec2 _S20 = (textureSize((map_Km), 0));
    vec2 px_2 = 1.0 / vec2(_S20);
    vec2 _S21 = vec2(px_2.x, 0.0);
    vec2 _S22 = vec2(0.0, px_2.y);
    return vec3(- dot((texture((map_Km), (_S17 + _S21))).xyz - (texture((map_Km), (_S17 - _S21))).xyz, grey_1) * 2.0, - dot((texture((map_Km), (_S17 - _S22))).xyz - (texture((map_Km), (_S17 + _S22))).xyz, grey_1) * 2.0, 1.0);
}

void main()
{
    const vec4 _S23 = vec4(0.0);
    SurfaceTargets_0 pout_0 = SurfaceTargets_x24init_0(_S23, _S23, _S23, _S23);
    vec2 st_0 = pass_tex_coord * scale0.xy + vec2(0.5) - scale0.xy * 0.5 + offset0.xy;
    vec2 uv_1 = vec2(st_0.x, 1.0 - st_0.y);
    vec4 tex_0 = (texture((texture0), (uv_1)));
    ivec2 _S24 = (textureSize((texture0), 0));
    vec3 outp_col_0;
    if((_S24.x) > 1)
    {
        outp_col_0 = tex_0.xyz;
    }
    else
    {
        outp_col_0 = tex_0.xyz * Kd.xyz;
    }
    bool _S25;
    float cut_0;
    if((m3d_maps.x) > 0.5)
    {
        vec4 a_1 = (texture((map_D), (uv_1)));
        float _S26 = a_1.w;
        if(_S26 < 1.0)
        {
            _S25 = true;
        }
        else
        {
            _S25 = !isGrey_0(a_1.xyz);
        }
        if(_S25)
        {
            cut_0 = _S26;
        }
        else
        {
            cut_0 = a_1.x;
        }
    }
    else
    {
        cut_0 = 1.0;
    }
    if(cut_0 < 0.5)
    {
        _S25 = true;
    }
    else
    {
        MeshVaryings_0 _S27 = MeshVaryings_0(gl_FragCoord, pass_world_pos, pass_screen_pos, pass_world_normal, pass_world_tangent, pass_world_bitangent, pass_tex_coord);
        _S25 = (d) <= (pointOrder_0(_S27));
    }
    if(_S25)
    {
        discard;
    }
    vec3 _S28 = Ke.xyz;
    vec3 glow_0;
    if((m3d_maps.y) > 0.5)
    {
        glow_0 = (texture((map_Ke), (uv_1))).xyz;
    }
    else
    {
        glow_0 = _S28;
    }
    vec3 N_1 = normalize(pass_world_normal);
    if((m3d_maps.z) > 0.5)
    {
        _S25 = true;
    }
    else
    {
        _S25 = (m3d_maps.w) > 0.5;
    }
    vec3 N_2;
    if(_S25)
    {
        if((m3d_maps.z) > 0.5)
        {
            vec3 _S29 = pictureNormal_0(uv_1);
            N_2 = _S29;
        }
        else
        {
            vec3 _S30 = pictureNormal_1(uv_1);
            N_2 = _S30;
        }
        MeshVaryings_0 _S31 = MeshVaryings_0(gl_FragCoord, pass_world_pos, pass_screen_pos, pass_world_normal, pass_world_tangent, pass_world_bitangent, pass_tex_coord);
        N_2 = toWorld_0(_S31, vec3(N_2.xy * Km, max(N_2.z, 0.05000000074505806)), N_1, st_0);
    }
    else
    {
        N_2 = N_1;
    }
    float rough_0;
    if((m3d_maps_pbr.x) > 0.5)
    {
        rough_0 = (texture((map_Pr), (uv_1))).x;
    }
    else
    {
        rough_0 = Pr;
    }
    float metal_0;
    if((m3d_maps_pbr.y) > 0.5)
    {
        metal_0 = (texture((map_Pm), (uv_1))).x;
    }
    else
    {
        metal_0 = Pm;
    }
    float _S32 = 1.0 - rough_0;
    float gloss_0 = _S32 * _S32 * mix(0.25, 1.0, metal_0);
    pout_0.fragDiffColor_0 = vec4(max(outp_col_0, glow_0 * 0.05000000074505806), 1.0);
    pout_0.fragPosition_0 = vec4(pass_world_pos, 1.0);
    if(gloss_0 > 0.10000000149011612)
    {
        cut_0 = 3.0 + clamp(gloss_0, 0.0, 1.0);
    }
    else
    {
        cut_0 = 1.0;
    }
    pout_0.fragNormal_0 = vec4(N_2, cut_0);
    pout_0.fragEmission_0 = vec4(vec3(0.20000000298023224) + glow_0 / max(pout_0.fragDiffColor_0.xyz, vec3(0.05000000074505806)), 1.0);
    SurfaceTargets_0 _S33 = pout_0;
    entryPointParam_main_fragDiffColor_0 = pout_0.fragDiffColor_0;
    entryPointParam_main_fragPosition_0 = _S33.fragPosition_0;
    entryPointParam_main_fragNormal_0 = _S33.fragNormal_0;
    entryPointParam_main_fragEmission_0 = _S33.fragEmission_0;
    return;
}

