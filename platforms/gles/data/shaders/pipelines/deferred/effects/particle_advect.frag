// made from particle_advect.frag.slang by shader_tool, change that one
// knows:
uniform sampler2D uSpawnPosLife;

uniform sampler2D uSpawnVelRot;

uniform sampler2D uExtra;

uniform sampler2D uPosLife;

uniform sampler2D uVelRot;

uniform vec3 gravity;
uniform float dt;
struct Targets_0
{
    vec4 fragPosLife_0;
    vec4 fragVelRot_0;
};

Targets_0 Targets_x24init_0(vec4 fragPosLife_1, vec4 fragVelRot_1)
{
    Targets_0 _S1;
    _S1.fragPosLife_0 = fragPosLife_1;
    _S1.fragVelRot_0 = fragVelRot_1;
    return _S1;
}

layout(location = 0) out vec4 entryPointParam_main_fragPosLife_0;

layout(location = 1) out vec4 entryPointParam_main_fragVelRot_0;

void main()
{
    const vec4 _S2 = vec4(0.0);
    Targets_0 pout_0 = Targets_x24init_0(_S2, _S2);
    ivec3 _S3 = ivec3(ivec2(gl_FragCoord.xy), 0);
    vec4 spawnPL_0 = (texelFetch((uSpawnPosLife), ((_S3)).xy, ((_S3)).z));
    vec4 spawnVR_0 = (texelFetch((uSpawnVelRot), ((_S3)).xy, ((_S3)).z));
    vec4 extra_0 = (texelFetch((uExtra), ((_S3)).xy, ((_S3)).z));
    if((spawnPL_0.w) > 0.0)
    {
        pout_0.fragPosLife_0 = spawnPL_0;
        pout_0.fragVelRot_0 = spawnVR_0;
        Targets_0 _S4 = pout_0;
        entryPointParam_main_fragPosLife_0 = pout_0.fragPosLife_0;
        entryPointParam_main_fragVelRot_0 = _S4.fragVelRot_0;
        return;
    }
    vec4 _S5 = (texelFetch((uPosLife), ((_S3)).xy, ((_S3)).z));
    vec4 pl_0 = _S5;
    vec4 vr_0 = (texelFetch((uVelRot), ((_S3)).xy, ((_S3)).z));
    if((_S5.w) <= 0.0)
    {
        pout_0.fragPosLife_0 = _S2;
        pout_0.fragVelRot_0 = _S2;
        Targets_0 _S6 = pout_0;
        entryPointParam_main_fragPosLife_0 = pout_0.fragPosLife_0;
        entryPointParam_main_fragVelRot_0 = _S6.fragVelRot_0;
        return;
    }
    vr_0.xyz = vr_0.xyz + gravity * dt;
    pl_0.xyz = pl_0.xyz + vr_0.xyz * dt;
    vr_0[3] = vr_0[3] + extra_0.x * dt;
    pl_0[3] = pl_0[3] - dt;
    pout_0.fragPosLife_0 = pl_0;
    pout_0.fragVelRot_0 = vr_0;
    Targets_0 _S7 = pout_0;
    entryPointParam_main_fragPosLife_0 = pout_0.fragPosLife_0;
    entryPointParam_main_fragVelRot_0 = _S7.fragVelRot_0;
    return;
}

