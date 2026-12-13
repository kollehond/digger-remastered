// Pixel shader: sample texture 0 unmodified.
sampler2D tex0 : register(s0);

float4 main(float2 tex : TEXCOORD0) : COLOR
{
  return tex2D(tex0, tex);
}
