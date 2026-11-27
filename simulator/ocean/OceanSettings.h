#pragma once
#include <DirectXMath.h>
#include <array>
#include <cstddef>
#include <cstdint>

constexpr uint32_t MaxOceanWaves = 8;

struct WaveGPU
{
    DirectX::XMFLOAT4 directionAmplitudeLength; // dx,dz, 진폭(m), 파장(m)
    DirectX::XMFLOAT4 steepnessPhasePadding;    // 수평 변위 계수 q, 위상(rad), 0, 0
};

struct FrameConstants
{
    DirectX::XMFLOAT4X4 viewProjection; // HLSL row_major, 전치하지 않음
    DirectX::XMFLOAT4 cameraPositionAndTime;
    DirectX::XMFLOAT4 sunDirectionAndExposure;
    DirectX::XMFLOAT4 waterColorAndRoughness;
    DirectX::XMUINT4 waveControls; // 파도 수, 표시 모드, 잔물결 on/off, 0
    std::array<WaveGPU, MaxOceanWaves> waves;
};

static_assert(sizeof(WaveGPU) == 32 && sizeof(FrameConstants) == 384);
static_assert(offsetof(FrameConstants, cameraPositionAndTime) == 64);
static_assert(offsetof(FrameConstants, sunDirectionAndExposure) == 80);
static_assert(offsetof(FrameConstants, waterColorAndRoughness) == 96);
static_assert(offsetof(FrameConstants, waveControls) == 112);
static_assert(offsetof(FrameConstants, waves) == 128);

struct OceanSettings
{
    std::array<WaveGPU, MaxOceanWaves> waves{};
    uint32_t waveCount = 0;
    DirectX::XMFLOAT3 waterColor{0.008f, 0.12f, 0.17f}; // linear RGB
    float roughness = 0.23f;
    float exposure = 1.0f;
};

OceanSettings MakeDefaultOceanSettings();
void ValidateOceanSettings(const OceanSettings& settings);

struct WaveReferenceSample
{
    DirectX::XMFLOAT3 position, tangentX, tangentZ;
};

// 독립적인 CPU 기준 계산. 렌더 프레임에서는 호출하지 않는다.
WaveReferenceSample EvaluateWaveReference(DirectX::XMFLOAT2 baseXZ, float timeSeconds, const WaveGPU& wave);
