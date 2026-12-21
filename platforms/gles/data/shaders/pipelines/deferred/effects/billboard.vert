// made from billboard.vert.slang by shader_tool, change that one
// knows:
uniform sampler2D uIndex;

uniform sampler2D uState;

uniform sampler2D uExtra;

uniform sampler2D uColor;

uniform sampler2D uLocal;

uniform sampler2D uGlyph;

uniform mat4x4 projectionMatrix;
uniform mat4x4 viewMatrix;
uniform mat4x4 camface_trans;
uniform vec3 camPos;
uniform int texWidth;
uniform int uFilterTexIndex;
uniform int uIndexBase;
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

BillboardVaryings_0 BillboardVaryings_x24init_0(vec4 clip_1, vec3 pass_wpos_1, vec2 pass_uv_1, vec4 pass_tint_1, int pass_is_font_1, vec4 pass_crown_1, vec3 pass_face_1)
{
    BillboardVaryings_0 _S1;
    _S1.clip_0 = clip_1;
    _S1.pass_wpos_0 = pass_wpos_1;
    _S1.pass_uv_0 = pass_uv_1;
    _S1.pass_tint_0 = pass_tint_1;
    _S1.pass_is_font_0 = pass_is_font_1;
    _S1.pass_crown_0 = pass_crown_1;
    _S1.pass_face_0 = pass_face_1;
    return _S1;
}

out vec3 pass_wpos;

out vec2 pass_uv;

flat out vec4 pass_tint;

flat out int pass_is_font;

flat out vec4 pass_crown;

flat out vec3 pass_face;

layout(location = 0) in vec3 pos;

void main()
{
    const vec4 _S2 = vec4(0.0);
    const vec3 _S3 = vec3(0.0);
    const vec2 _S4 = vec2(0.0);
    BillboardVaryings_0 vout_0 = BillboardVaryings_x24init_0(_S2, _S3, _S4, _S2, 0, _S2, _S3);
    int _S5 = max(texWidth, 1);
    int li_0 = uIndexBase + int(uint(gl_InstanceID));
    int _S6 = li_0 % _S5;
    int _S7 = li_0 / _S5;
    ivec3 _S8 = ivec3(ivec2(_S6, _S7), 0);
    int id_0 = int((texelFetch((uIndex), ((_S8)).xy, ((_S8)).z)).x + 0.5);
    int _S9 = id_0 % _S5;
    int _S10 = id_0 / _S5;
    ivec3 _S11 = ivec3(ivec2(_S9, _S10), 0);
    vec4 st_0 = (texelFetch((uState), ((_S11)).xy, ((_S11)).z));
    vec4 ex_0 = (texelFetch((uExtra), ((_S11)).xy, ((_S11)).z));
    bool _S12;
    if((st_0.w) <= 0.0)
    {
        _S12 = true;
    }
    else
    {
        _S12 = int(ex_0.z + 0.5) != (uFilterTexIndex);
    }
    if(_S12)
    {
        vout_0.pass_wpos_0 = _S3;
        vout_0.pass_uv_0 = _S4;
        vout_0.pass_tint_0 = vec4(1.0);
        vout_0.pass_is_font_0 = 0;
        vout_0.pass_crown_0 = _S2;
        vout_0.pass_face_0 = vec3(0.0, 1.0, 0.0);
        vout_0.clip_0 = vec4(2.0, 2.0, 2.0, 1.0);
        BillboardVaryings_0 _S13 = vout_0;
        gl_Position = vout_0.clip_0;
        pass_wpos = _S13.pass_wpos_0;
        pass_uv = _S13.pass_uv_0;
        pass_tint = _S13.pass_tint_0;
        pass_is_font = _S13.pass_is_font_0;
        pass_crown = _S13.pass_crown_0;
        pass_face = _S13.pass_face_0;
        return;
    }
    float _S14 = max(ex_0.x, 0.0010000000474974513);
    float _S15 = max(ex_0.w, 0.0010000000474974513);
    int mode_0 = int(ex_0.y + 0.5);
    bool _S16 = mode_0 >= 2;
    int basisMode_0;
    if(_S16)
    {
        basisMode_0 = mode_0 - 2;
    }
    else
    {
        basisMode_0 = mode_0;
    }
    int _S17;
    if(_S16)
    {
        _S17 = 1;
    }
    else
    {
        _S17 = 0;
    }
    vout_0.pass_is_font_0 = _S17;
    vout_0.pass_tint_0 = (texelFetch((uColor), ((_S11)).xy, ((_S11)).z));
    vout_0.pass_crown_0 = _S2;
    const vec3 _S18 = vec3(0.0, 1.0, 0.0);
    vout_0.pass_face_0 = _S18;
    float _S19 = pos.x * _S14;
    float _S20 = pos.y * _S15;
    vec3 anchor_0 = st_0.xyz;
    vec3 faceDir_0;
    if(_S17 != 0)
    {
        vec2 planeOff_0 = (texelFetch((uLocal), ((_S11)).xy, ((_S11)).z)).xy;
        if(basisMode_0 == 0)
        {
            vout_0.pass_wpos_0 = anchor_0 + (((camface_trans) * (vec4(planeOff_0.x, planeOff_0.y, 0.0, 0.0)))).xyz + (((camface_trans) * (vec4(_S19, _S20, 0.0, 0.0)))).xyz;
        }
        else
        {
            const vec3 lockAxis_0 = vec3(0.0, 0.0, 1.0);
            vec3 toCam_0 = camPos - anchor_0;
            vec3 faceDir_1 = toCam_0 - lockAxis_0 * dot(toCam_0, lockAxis_0);
            if((dot(faceDir_1, faceDir_1)) < 9.99999993922529029e-09)
            {
                faceDir_0 = _S18;
            }
            else
            {
                faceDir_0 = faceDir_1;
            }
            vec3 right_0 = normalize(cross(normalize(faceDir_0), lockAxis_0));
            vout_0.pass_wpos_0 = anchor_0 + right_0 * planeOff_0.x + lockAxis_0 * planeOff_0.y + right_0 * _S19 + lockAxis_0 * _S20;
        }
    }
    else
    {
        if(basisMode_0 == 0)
        {
            vout_0.pass_wpos_0 = anchor_0 + (((camface_trans) * (vec4(_S19, _S20, 0.0, 0.0)))).xyz;
        }
        else
        {
            const vec3 lockAxis_1 = vec3(0.0, 0.0, 1.0);
            vec3 toCam_1 = camPos - anchor_0;
            vec3 faceDir_2 = toCam_1 - lockAxis_1 * dot(toCam_1, lockAxis_1);
            if((dot(faceDir_2, faceDir_2)) < 9.99999993922529029e-09)
            {
                faceDir_0 = _S18;
            }
            else
            {
                faceDir_0 = faceDir_2;
            }
            vec3 faceDir_3 = normalize(faceDir_0);
            vout_0.pass_wpos_0 = anchor_0 + normalize(cross(faceDir_3, lockAxis_1)) * _S19 + lockAxis_1 * _S20;
            vout_0.pass_crown_0 = vec4((texelFetch((uLocal), ((_S11)).xy, ((_S11)).z)).zw, _S14, _S15);
            vout_0.pass_face_0 = faceDir_3;
        }
    }
    float u_0 = pos.x * 0.5 + 0.5;
    float v_0 = pos.y * 0.5 + 0.5;
    if((vout_0.pass_is_font_0) != 0)
    {
        vec4 glyph_0 = (texelFetch((uGlyph), ((_S11)).xy, ((_S11)).z));
        vout_0.pass_uv_0 = vec2(mix(glyph_0.x, glyph_0.z, u_0), mix(glyph_0.w, glyph_0.y, v_0));
    }
    else
    {
        vout_0.pass_uv_0 = vec2(u_0, v_0);
    }
    vout_0.clip_0 = (((projectionMatrix) * ((((viewMatrix) * (vec4(vout_0.pass_wpos_0, 1.0)))))));
    BillboardVaryings_0 _S21 = vout_0;
    gl_Position = vout_0.clip_0;
    pass_wpos = _S21.pass_wpos_0;
    pass_uv = _S21.pass_uv_0;
    pass_tint = _S21.pass_tint_0;
    pass_is_font = _S21.pass_is_font_0;
    pass_crown = _S21.pass_crown_0;
    pass_face = _S21.pass_face_0;
    return;
}

