#pragma target 4.5
#pragma exclude_renderers gles gles3 webgpu
Texture2D uSrc; Texture2D uLit;
SamplerState sampler_LinearClamp;
float4 uSize; // one pixel of the source, and the direction
float4 uHow;  // mode, gain, 1 = upside down
#define uPx uSize.xy
#define uDir uSize.zw
#define uMode uHow.x
#define uGain uHow.y
#define LIT(p) uLit.SampleLevel(sampler_LinearClamp, p, 0).rgb
#define SRC(p) uSrc.SampleLevel(sampler_LinearClamp, p, 0).rgb
#include "MeGUIPost.hlsl"
struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
V2P vert(uint id : SV_VertexID) {
    V2P o;
    float2 p = float2((id << 1) & 2, id & 2);
    o.uv = p; o.pos = float4(p * 2. - 1., .5, 1.);
#ifndef SHADER_API_GLCORE // everywhere else the first row is the top one
    o.pos.y = -o.pos.y;
#endif
    return o;
}
float4 frag(V2P i) : SV_Target { return post(i.uv); }
float4 copy(V2P i) : SV_Target { return float4(SRC(float2(i.uv.x, uHow.z > .5 ? 1. - i.uv.y : i.uv.y)), 1.); }
