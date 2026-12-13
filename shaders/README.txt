Compile with Tser's shadercompiler (Windows; works under wine):
    shadercompiler.exe vs.hlsl vs.vsu /vs
    shadercompiler.exe ps.hlsl ps.psu /ps
Copy vs.vsu and ps.psu into the project root (next to the Makefile).
Alternative: libxenon's own xenos/texture examples ship compiled .psu/.vsu
files; any pair that (vs) passes through float4 position + float2 texcoord0
and (ps) samples texture 0 will work, but check the vertex layout matches.
