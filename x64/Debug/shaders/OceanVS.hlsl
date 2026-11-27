#include "WaveMath.hlsli"

OceanVSOutput main(float3 position : POSITION)
{
    WaveSample wave = EvaluateWaves(position.xz, cameraPositionAndTime.w);
    OceanVSOutput output;
    // 월드 변환은 identity. CPU view*projection과 같은 row-vector 규약.
    output.clipPosition = mul(float4(wave.position, 1), viewProjection);
    output.worldPosition = wave.position;
    output.worldNormal = wave.normal;
    output.baseXZ = position.xz;
    return output;
}
