// made from decal.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D screen_position;

uniform sampler2D screen_normal;

uniform sampler2D uAlbedo;

uniform float decal_alpha;
uniform vec4 decal_uv;
uniform int hasAlbedo;
uniform vec3 tr_pos;
uniform vec4 tr_rot;
uniform mat3x3 tr_scl;
struct Targets_0
{
    vec4 fragDiffColor_0;
};

Targets_0 Targets_x24init_0(vec4 fragDiffColor_1)
{
    Targets_0 _S1;
    _S1.fragDiffColor_0 = fragDiffColor_1;
    return _S1;
}

vec3 quat_mult_vec3_0(vec3 v_0, vec4 q_0)
{
    vec3 _S2 = q_0.xyz;
    return v_0 + 2.0 * cross(_S2, cross(_S2, v_0) + q_0.w * v_0);
}

layout(location = 0) out vec4 entryPointParam_main_fragDiffColor_0;

void main()
{
    Targets_0 pout_0 = Targets_x24init_0(vec4(0.0));
    ivec3 _S3 = ivec3(ivec2(gl_FragCoord.xy), 0);
    vec4 gpos_0 = (texelFetch((screen_position), ((_S3)).xy, ((_S3)).z));
    if((gpos_0.w) < 0.5)
    {
        discard;
    }
    vec3 unrot_0 = quat_mult_vec3_0(gpos_0.xyz - tr_pos, vec4(- tr_rot.xyz, tr_rot.w));
    vec3 across_0 = cross(tr_scl[1], tr_scl[2]);
    vec3 local_0 = vec3(dot(unrot_0, across_0), dot(unrot_0, cross(tr_scl[2], tr_scl[0])), dot(unrot_0, cross(tr_scl[0], tr_scl[1]))) / dot(tr_scl[0], across_0);
    vec3 absLocal_0 = abs(local_0);
    bool _S4;
    if((absLocal_0.x) > 1.0)
    {
        _S4 = true;
    }
    else
    {
        _S4 = (absLocal_0.y) > 1.0;
    }
    if(_S4)
    {
        _S4 = true;
    }
    else
    {
        _S4 = (absLocal_0.z) > 1.0;
    }
    if(_S4)
    {
        discard;
    }
    ivec3 _S5 = ivec3(ivec2(gl_FragCoord.xy), 0);
    if((dot(normalize((texelFetch((screen_normal), ((_S5)).xy, ((_S5)).z)).xyz), normalize(- quat_mult_vec3_0(vec3(0.0, 1.0, 0.0), tr_rot)))) < 0.15000000596046448)
    {
        discard;
    }
    vec2 pass_uv_0 = (local_0.xz * 0.5 + 0.5) * decal_uv.xy + decal_uv.zw;
    vec4 col_0;
    if((hasAlbedo) != 0)
    {
        col_0 = (texture((uAlbedo), (pass_uv_0)));
        col_0[3] = col_0[3] * decal_alpha;
        if((col_0.w) < 0.0099999997764825821)
        {
            discard;
        }
    }
    else
    {
        vec2 c_0 = pass_uv_0 * 2.0 - 1.0;
        float d_0 = dot(c_0, c_0);
        if(d_0 > 1.0)
        {
            discard;
        }
        col_0 = vec4(0.11999999731779099, 0.47999998927116394, 0.92000001668930054, decal_alpha * (1.0 - d_0));
    }
    pout_0.fragDiffColor_0 = col_0;
    entryPointParam_main_fragDiffColor_0 = pout_0.fragDiffColor_0;
    return;
}

