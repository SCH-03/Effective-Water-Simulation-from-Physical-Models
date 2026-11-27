#ifndef OCEAN_FRAME
#define OCEAN_FRAME

struct WaveGPU
{
    float4 directionAmplitudeLength;
    float4 steepnessPhasePadding;
};

// OceanSettings.h의 FrameConstants와 같은 순서/크기. float4 하나는 16바이트.
cbuffer FrameConstants : register(b0)
{
    row_major float4x4 viewProjection;
    float4 cameraPositionAndTime;
    float4 sunDirectionAndExposure;
    float4 waterColorAndRoughness;
    uint4 waveControls;
    WaveGPU waves[8];
};

struct OceanVSOutput
{
    float4 clipPosition : SV_POSITION;
    float3 worldPosition : TEXCOORD0;
    float3 worldNormal : TEXCOORD1;
    float2 baseXZ : TEXCOORD2;
};
#endif
