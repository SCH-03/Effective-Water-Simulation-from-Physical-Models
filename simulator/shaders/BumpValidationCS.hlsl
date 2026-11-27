#include "HeightBump.hlsli"

// 검사용 셰이더. 실제 물 렌더링에는 CS를 사용하지 않는다.
RWStructuredBuffer<float4> results : register(u0);

[numthreads(1, 1, 1)] void main(uint3 id : SV_DispatchThreadID)
{
    float4 heights = float4(0.5, 0.5, 0.5, 0.5);
    float3 tangentU = float3(20.0, 0.0, 0.0);
    float3 tangentV = float3(0.0, 0.0, -20.0);
    float2 texelUV = float2(0.25, 0.5);
    results[0] = float4(HeightBumpNormal(heights, texelUV, 2.0, 0.5, tangentU, tangentV), 0.0);
    heights = float4(0.25, 0.75, 0.5, 0.5);
    results[1] = float4(HeightBumpNormal(heights, texelUV, 2.0, 0.5, tangentU, tangentV), 0.0);
    heights = float4(0.5, 0.5, 0.25, 0.75);
    results[2] = float4(HeightBumpNormal(heights, texelUV, 2.0, 0.5, tangentU, tangentV), 0.0);
    heights = float4(0.25, 0.75, 0.25, 0.75);
    results[3] = float4(HeightBumpNormal(heights, texelUV, 2.0, 0.0, tangentU, tangentV), 0.0);
    heights = float4(0.25, 0.75, 0.5, 0.5);
    results[4] = float4(HeightBumpNormal(heights, texelUV, 4.0, 0.5, tangentU, tangentV), 0.0);
    heights = float4(0.5, 0.5, 0.5, 0.5);
    tangentU.y = 3.0;
    results[5] = float4(HeightBumpNormal(heights, texelUV, 2.0, 0.5, tangentU, tangentV), 0.0);
}
