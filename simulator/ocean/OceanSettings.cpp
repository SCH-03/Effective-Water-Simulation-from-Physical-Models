#include "OceanSettings.h"
#include <cmath>
#include <stdexcept>

using namespace DirectX;

OceanSettings MakeDefaultOceanSettings()
{
    OceanSettings s;
    const auto add = [&](float dx, float dz, float a, float length, float q, float phase)
    {
        const float norm = std::sqrt(dx * dx + dz * dz);
        s.waves[s.waveCount++] = {{dx / norm, dz / norm, a, length}, {q, phase, 0, 0}};
    };
    add(1, 0.3f, 1.25f, 38, 0.8f, 0);
    add(0.6f, 1, 0.70f, 24, 0.7f, 1.7f);
    add(-0.8f, 0.5f, 0.45f, 16, 0.65f, 3.2f);
    add(1, -0.7f, 0.25f, 11, 0.6f, 0.8f);
    add(-0.2f, 1, 0.15f, 8, 0.5f, 4.1f);
    return s;
}

void ValidateOceanSettings(const OceanSettings& s)
{
    if (s.waveCount > MaxOceanWaves)
        throw std::invalid_argument("At most 8 waves are supported.");
    float compression = 0;
    for (uint32_t i = 0; i < s.waveCount; ++i)
    {
        const auto a = s.waves[i].directionAmplitudeLength, b = s.waves[i].steepnessPhasePadding;
        if (!std::isfinite(a.x) || !std::isfinite(a.y) || !std::isfinite(a.z) || !std::isfinite(a.w) ||
            !std::isfinite(b.x) || !std::isfinite(b.y) || a.z < 0 || a.w <= 0 || b.x < 0 ||
            std::abs(a.x * a.x + a.y * a.y - 1) > 0.001f)
            throw std::invalid_argument(
                "Wave needs finite values, unit direction, amplitude >= 0, length > 0, q >= 0.");
        const float k = XM_2PI / a.w;
        if (!std::isfinite(k) || !std::isfinite(9.81f * k))
            throw std::invalid_argument("Wave length is too small to evaluate a finite frequency.");
        compression += std::abs(b.x * a.z * k);
    }
    if (!std::isfinite(compression) || compression > 0.8f)
        throw std::invalid_argument("Sum(q * amplitude * waveNumber) must not exceed 0.8 (prevents folds).");
    if (!std::isfinite(s.roughness) || s.roughness < 0.05f || s.roughness > 1 || !std::isfinite(s.exposure) ||
        s.exposure <= 0 || !std::isfinite(s.waterColor.x) || !std::isfinite(s.waterColor.y) ||
        !std::isfinite(s.waterColor.z) || s.waterColor.x < 0 || s.waterColor.y < 0 || s.waterColor.z < 0)
        throw std::invalid_argument("Invalid water color, roughness or exposure.");
}

WaveReferenceSample EvaluateWaveReference(XMFLOAT2 uv, float time, const WaveGPU& wave)
{
    const auto a = wave.directionAmplitudeLength, b = wave.steepnessPhasePadding;
    const float k = XM_2PI / a.w, angle = k * (a.x * uv.x + a.y * uv.y) - std::sqrt(9.81f * k) * time + b.y;
    const float s = std::sin(angle), c = std::cos(angle), ak = a.z * k, qak = b.x * ak;
    return {{uv.x + b.x * a.z * a.x * c, a.z * s, uv.y + b.x * a.z * a.y * c},
            {1 - qak * a.x * a.x * s, ak * a.x * c, -qak * a.x * a.y * s},
            {-qak * a.x * a.y * s, ak * a.y * c, 1 - qak * a.y * a.y * s}};
}
