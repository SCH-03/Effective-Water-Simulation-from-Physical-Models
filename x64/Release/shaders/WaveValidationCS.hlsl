#include "WaveMath.hlsli"
RWStructuredBuffer<float4> samples : register(u0);
[numthreads(4, 1, 1)] // 컴퓨트 셰이더에 논리 스레드 4개를 지정
    void
    main(uint3 id : SV_DispatchThreadID)
{
    const float2 points[4] = {float2(0, 0), float2(3, 4), float2(-11, 7), float2(28, -16)};
    WaveSample wave = EvaluateWaves(points[id.x], cameraPositionAndTime.w);
    samples[2 * id.x] = float4(wave.position, 0);
    samples[2 * id.x + 1] = float4(wave.normal, 0);
}
