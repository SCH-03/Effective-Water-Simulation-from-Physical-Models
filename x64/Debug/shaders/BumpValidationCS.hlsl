#include "HeightBump.hlsli"
#include "LessonSpecular.hlsli"
#include "WaterFresnel.hlsli"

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
    float3 up = float3(0.0, 1.0, 0.0);
    results[6] =
        float4(BlinnPhongSpecular(up, up, up, 2.0), BlinnPhongSpecular(up, up, float3(0.96, 0.28, 0.0), 2.0),
               BlinnPhongSpecular(up, -up, up, 2.0), BlinnPhongSpecular(up, up, -up, 2.0));
    results[7] = float4(SchlickFresnel(1.0, WaterF0), SchlickFresnel(0.0, WaterF0),
                        SchlickFresnel(0.5, WaterF0), SchlickFresnel(2.0, WaterF0));
}
