struct Targets
{
  float4 fragColor : SV_Target0;
};

[shader("fragment")]
Targets main()
{
  Targets pout = {};
  //fragColor = vec4(1.0, 1.0, 1.0, 1.0);
  return pout;
}
