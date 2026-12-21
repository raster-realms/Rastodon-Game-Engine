// made from depth_only.frag.slang by shader_tool, change that one
// knows:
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

layout(location = 0) out vec4 entryPointParam_main_fragColor_0;

void main()
{
    entryPointParam_main_fragColor_0 = Targets_x24init_0(vec4(0.0)).fragColor_0;
    return;
}

