#ifndef OCEAN_WAVE_MATH
#define OCEAN_WAVE_MATH
#include "Frame.hlsli"
#include "GerstnerWave.hlsli"

struct WaveSample
{
    float3 position;
    float3 normal;
};

WaveSample EvaluateWaves(float2 baseXZ, float timeSeconds)
{
    WaveSample result;
    result.position = float3(baseXZ.x, 0, baseXZ.y);
    // 표면을 X/Z 방향으로 따라가는 접선. 기준 평면 성분은 한 번만 더한다.
    float3 tangentX = float3(1, 0, 0);
    float3 tangentZ = float3(0, 0, 1);
    [loop] for (uint i = 0; i < waveControls.x; ++i)
    {
        float2 d = waves[i].directionAmplitudeLength.xy;
        float A = waves[i].directionAmplitudeLength.z;
        float wavelength = waves[i].directionAmplitudeLength.w;
        float q = waves[i].steepnessPhasePadding.x;
        // 모든 파도는 같은 기준점에서 평가한다. 변위된 좌표를 재입력하지 않는다.
        GerstnerWave wave = SampleGerstner(baseXZ, timeSeconds, d, A, wavelength, q,
                                           waves[i].steepnessPhasePadding.y);
        result.position += wave.displacement;
        tangentX += wave.derivativeX;
        tangentZ += wave.derivativeZ;
    }
    // 이 순서의 외적은 평면에서 (0,1,0)을 만든다.
    result.normal = normalize(cross(tangentZ, tangentX));
    return result;
}
#endif
