// made from billboard.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D uAlbedo;

uniform int hasAlbedo;
uniform float uAlphaCut;
struct Targets_0
{
    vec4 fragDiffColor_0;
    vec4 fragPosition_0;
    vec4 fragNormal_0;
    vec4 fragEmission_0;
};

Targets_0 Targets_x24init_0(vec4 fragDiffColor_1, vec4 fragPosition_1, vec4 fragNormal_1, vec4 fragEmission_1)
{
    Targets_0 _S1;
    _S1.fragDiffColor_0 = fragDiffColor_1;
    _S1.fragPosition_0 = fragPosition_1;
    _S1.fragNormal_0 = fragNormal_1;
    _S1.fragEmission_0 = fragEmission_1;
    return _S1;
}

struct BillboardVaryings_0
{
    vec4 clip_0;
    vec3 pass_wpos_0;
    vec2 pass_uv_0;
    vec4 pass_tint_0;
    int pass_is_font_0;
    vec4 pass_crown_0;
    vec3 pass_face_0;
};

void crownLight_0(BillboardVaryings_0 pin_0, inout Targets_0 pout_0)
{
    const vec3 up_0 = vec3(0.0, 0.0, 1.0);
    vec3 right_0 = normalize(cross(pin_0.pass_face_0, up_0));
    float x_0 = pin_0.pass_uv_0.x * 2.0 - 1.0;
    float y_0 = pin_0.pass_uv_0.y * 2.0 - 1.0;
    float halfW_0 = pin_0.pass_crown_0.z;
    float deep_0;
    vec3 o_0;
    if((pin_0.pass_crown_0.x) > 1.5)
    {
        float _S2 = max(0.5 - 0.5 * y_0, 0.059999998658895493);
        float deep_1 = halfW_0 * sqrt(max(_S2 * _S2 - x_0 * x_0, 0.0));
        vec3 o_1 = right_0 * (x_0 * halfW_0) + pin_0.pass_face_0 * deep_1;
        vec3 o_2 = o_1 + up_0 * (0.5 * length(o_1) + 0.019999999552965164);
        deep_0 = deep_1;
        o_0 = o_2;
    }
    else
    {
        float c_0 = pin_0.pass_crown_0.y;
        float _S3 = y_0 - c_0;
        float yy_0 = _S3 / max(1.0 - c_0, 0.10000000149011612);
        float in2_0 = 1.0 - x_0 * x_0 - yy_0 * yy_0;
        bool _S4;
        if(yy_0 < -0.94999998807907104)
        {
            _S4 = (abs(x_0)) < 0.15000000596046448;
        }
        else
        {
            _S4 = false;
        }
        if(_S4)
        {
            pout_0.fragNormal_0 = vec4(normalize(pin_0.pass_face_0 + right_0 * (x_0 * 5.0)), 1.0);
            return;
        }
        float deep_2 = halfW_0 * sqrt(max(in2_0, 0.0));
        vec3 _S5 = right_0 * (x_0 * halfW_0) + up_0 * (_S3 * pin_0.pass_crown_0.w) + pin_0.pass_face_0 * deep_2;
        deep_0 = deep_2;
        o_0 = _S5;
    }
    vec3 n_0 = normalize(normalize(o_0) * 0.80000001192092896 + up_0 * 0.44999998807907104);
    pout_0.fragNormal_0 = vec4(n_0, 1.0);
    pout_0.fragPosition_0 = vec4(pin_0.pass_wpos_0 + pin_0.pass_face_0 * deep_0 * 0.85000002384185791 + n_0 * 0.89999997615814209, 0.0);
    return;
}

layout(location = 0) out vec4 entryPointParam_main_fragDiffColor_0;

layout(location = 1) out vec4 entryPointParam_main_fragPosition_0;

layout(location = 2) out vec4 entryPointParam_main_fragNormal_0;

layout(location = 3) out vec4 entryPointParam_main_fragEmission_0;

in vec3 pass_wpos;

in vec2 pass_uv;

flat in vec4 pass_tint;

flat in int pass_is_font;

flat in vec4 pass_crown;

flat in vec3 pass_face;

void main()
{
    const vec4 _S6 = vec4(0.0);
    Targets_0 pout_1 = Targets_x24init_0(_S6, _S6, _S6, _S6);
    const vec4 _S7 = vec4(1.0, 1.0, 1.0, 1.0);
    vec4 col_0;
    if((hasAlbedo) != 0)
    {
        if(pass_is_font != 0)
        {
            float a_0 = (texture((uAlbedo), (pass_uv))).x;
            if(a_0 < 0.0099999997764825821)
            {
                discard;
            }
            col_0 = vec4(pass_tint.xyz * a_0, a_0 * pass_tint.w);
        }
        else
        {
            vec4 col_1 = (texture((uAlbedo), (pass_uv)));
            if((col_1.w) < (max(uAlphaCut, 0.0099999997764825821)))
            {
                discard;
            }
            col_0 = col_1;
        }
    }
    else
    {
        vec2 c_1 = pass_uv * 2.0 - 1.0;
        if((dot(c_1, c_1)) > 1.0)
        {
            discard;
        }
        col_0 = _S7;
    }
    pout_1.fragDiffColor_0 = vec4(col_0.xyz, 1.0);
    pout_1.fragPosition_0 = vec4(pass_wpos, 1.0);
    pout_1.fragNormal_0 = vec4(0.0, 0.0, 1.0, 1.0);
    if(pass_is_font != 0)
    {
        pout_1.fragEmission_0 = vec4(pass_tint.xyz * 0.20000000298023224, 1.0);
    }
    else
    {
        pout_1.fragEmission_0 = vec4(vec3(0.20000000298023224), 1.0);
    }
    if((pass_crown.x) > 0.5)
    {
        BillboardVaryings_0 _S8 = BillboardVaryings_0(gl_FragCoord, pass_wpos, pass_uv, pass_tint, pass_is_font, pass_crown, pass_face);
        crownLight_0(_S8, pout_1);
    }
    Targets_0 _S9 = pout_1;
    entryPointParam_main_fragDiffColor_0 = pout_1.fragDiffColor_0;
    entryPointParam_main_fragPosition_0 = _S9.fragPosition_0;
    entryPointParam_main_fragNormal_0 = _S9.fragNormal_0;
    entryPointParam_main_fragEmission_0 = _S9.fragEmission_0;
    return;
}

