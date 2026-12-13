// Pass-through vertex shader: clip-space position + texcoord0.
// Vertex layout (xenon_plat_xe.c): float4 POSITION, float2 TEXCOORD0.
struct VS_IN  { float4 pos : POSITION;  float2 tex : TEXCOORD0; };
struct VS_OUT { float4 pos : POSITION;  float2 tex : TEXCOORD0; };

VS_OUT main(VS_IN i)
{
  VS_OUT o;
  o.pos = i.pos;
  o.tex = i.tex;
  return o;
}
