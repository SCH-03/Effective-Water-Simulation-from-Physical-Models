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
    // phase : 현재 정점이 파도의 어느 부분에 있는지.
    // 거리와 시간을 sin, cos에 넣을 각도로 바꾸는 계산
    float k = 6.28318530718 / wavelength;   // 파수 k,  wavelength: 파장 , 1m 이동시 위상이 몇 라디안 변하는지
    float omega = sqrt(9.81 * k);           // 각주파수 omega(rad/s) 파도가 시간에 따라 얼마나 빠르게 진동하는지를 나타내는 각주파수, 중력가속도 9.81

    // 파수 k : 2파이 동안 얼마나 자주 반복되는가 (rad/m) 거리당 위상이 얼마나 변하는지
    // dot(direction, baseXZ) : 파도의 진행방향 direction으로 baseXZ 정점이 얼마나 이동했는가 (m)
    // 각주파수 omega : 위상변화속도 rad/s
    float phase = k * dot(direction, baseXZ) - omega * seconds + phaseOffset;
    float s, c;
    sincos(phase, s, c); // phase 각도값에서의 sin, cos값을 반환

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
