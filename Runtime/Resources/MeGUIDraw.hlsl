// The parts of the shader that belong to Unity. A shader for your own effect defines MEGUI_EFFECT, includes this file and adds
//   float3 effect(float2 uv, float aspect, float time) { ... }     with BACK, BACK2 and ACCENT for the colors of the theme.
#pragma target 4.5
#pragma exclude_renderers gles gles3 webgpu
struct MeGUIInstance { float4 rect, uv, clip; uint c0, c1, c2, corners; float4 p, mask; uint how; };
StructuredBuffer<MeGUIInstance> _MeGUIInstances;
int _MeGUIFirst;
float2 uView; float uTime; float uEmit;
Texture2D uAtlas; Texture2D uTex; Texture2D uBlur; Texture2D uSharp;
SamplerState sampler_PointClamp; SamplerState sampler_LinearClamp;
struct V2P {
    float4 pos : SV_Position;
    nointerpolation float4 rect : TEXCOORD0; nointerpolation float4 uv : TEXCOORD1; nointerpolation float4 clip : TEXCOORD2;
    nointerpolation float4 c0 : TEXCOORD3; nointerpolation float4 c1 : TEXCOORD4; nointerpolation float4 c2 : TEXCOORD5;
    nointerpolation uint corners : TEXCOORD6; nointerpolation float4 p : TEXCOORD7;
    float4 at : TEXCOORD8;
    nointerpolation float4 mask : TEXCOORD9; nointerpolation uint how : TEXCOORD10;
};
static float4 vRect, vUV, vClip, vC0, vC1, vC2, vP, vMask, oColor;
static uint vCorners, vHow;
static float2 vPos, vTex;
// A render texture in Unity starts at the bottom.
#define ATLAS(p) uAtlas.SampleLevel(sampler_PointClamp, p, 0).r
#define IMAGE(p) uTex.SampleLevel(sampler_LinearClamp, float2((p).x, 1. - (p).y), 0)
#define BEHIND(p) uBlur.SampleLevel(sampler_LinearClamp, float2((p).x, uView.y - (p).y) / uView, 0).rgb
#define SHARP(p) uSharp.SampleLevel(sampler_LinearClamp, float2((p).x, uView.y - (p).y) / uView, 0).rgb
#include "MeGUIShapes.hlsl"

float4 meguiColor(uint c) { return float4(c & 255u, (c >> 8) & 255u, (c >> 16) & 255u, c >> 24) / 255.; }
V2P vert(uint id : SV_VertexID, uint instance : SV_InstanceID) {
    MeGUIInstance i = _MeGUIInstances[instance + uint(_MeGUIFirst)];
    V2P o;
    uint at = id < 3u ? id : id == 3u ? 2u : id == 4u ? 1u : 3u; // Unity has no triangle strips
    float2 c = float2(at & 1u, at >> 1);
    int k = int(i.p.w + .5);
    float grow = k == 4 ? i.p.z * 2. : (k == 1 || k == 10) ? 0. : 1.;
    float2 lo = i.rect.xy, hi = i.rect.xy + i.rect.zw;
    if (k == 20 && i.uv.z > 0.) { lo = min(lo, i.uv.xy); hi = max(hi, i.uv.xy + i.uv.zw); grow = 1. + i.p.y * .25; }
    float2 p = lo - grow + c * (hi - lo + 2. * grow);
    o.at = float4(p, lerp(i.uv.xy, i.uv.zw, c));
    o.rect = i.rect; o.uv = i.uv; o.clip = i.clip; o.c0 = meguiColor(i.c0); o.c1 = meguiColor(i.c1); o.c2 = meguiColor(i.c2); o.corners = i.corners; o.p = i.p; o.mask = i.mask; o.how = i.how;
    o.pos = float4(p.x / uView.x * 2. - 1., 1. - p.y / uView.y * 2., .5, 1.);
#ifndef SHADER_API_GLCORE // everywhere else the first row is the top one
    o.pos.y = -o.pos.y;
#endif
    return o;
}
float4 frag(V2P i) : SV_Target {
    vRect = i.rect; vUV = i.uv; vClip = i.clip; vC0 = i.c0; vC1 = i.c1; vC2 = i.c2; vCorners = i.corners; vP = i.p; vMask = i.mask; vHow = i.how; vPos = i.at.xy; vTex = i.at.zw;
    oColor = float4(0, 0, 0, 0);
    shade();
    emission();
    return oColor;
}
