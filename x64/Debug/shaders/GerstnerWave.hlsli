// 한 성분의 변위와 변위의 편미분. direction은 단위 XZ 벡터다.
struct GerstnerWave
{
    float3 displacement;
    float3 derivativeX;
    float3 derivativeZ;
};

GerstnerWave SampleGerstner(float2 baseXZ, float seconds, float2 direction, float amplitude,
                            float wavelength, float steepness, float phaseOffset)
{
    float k = 6.28318530718 / wavelength;
    float omega = sqrt(9.81 * k);
    float phase = k * dot(direction, baseXZ) - omega * seconds + phaseOffset;
    float s, c;
    sincos(phase, s, c);

    float horizontal = steepness * amplitude;
    GerstnerWave wave;
    wave.displacement = float3(horizontal * direction.x * c, amplitude * s, horizontal * direction.y * c);

    // 위상을 한 단위 움직였을 때의 변위 변화에 d(phase)/dx 또는 d(phase)/dz를 곱한다.
    float3 derivativePhase = float3(-horizontal * direction.x * s, amplitude * c,
                                    -horizontal * direction.y * s);
    wave.derivativeX = derivativePhase * (k * direction.x);
    wave.derivativeZ = derivativePhase * (k * direction.y);
    return wave;
}
