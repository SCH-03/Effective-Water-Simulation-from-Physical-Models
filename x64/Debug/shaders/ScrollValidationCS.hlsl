#include "TextureScroll.hlsli"

cbuffer ScrollTestFrame : register(b0)
{
    float4 timeSpeedTiling;
};

RWStructuredBuffer<float2> samples : register(u0);

[numthreads(1, 1, 1)] void main(uint3 id : SV_DispatchThreadID)
{ samples[0] = ScrollUV(float2(0.25, 0.75), timeSpeedTiling); }
