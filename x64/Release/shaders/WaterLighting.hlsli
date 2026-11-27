#ifndef OCEAN_LIGHTING
#define OCEAN_LIGHTING

float3 LinearToSRGB(float3 c)
{
    c = saturate(c);
    return float3(c.x <= 0.0031308 ? 12.92 * c.x : 1.055 * pow(c.x, 1.0 / 2.4) - 0.055,
                  c.y <= 0.0031308 ? 12.92 * c.y : 1.055 * pow(c.y, 1.0 / 2.4) - 0.055,
                  c.z <= 0.0031308 ? 12.92 * c.z : 1.055 * pow(c.z, 1.0 / 2.4) - 0.055);
}

float3 SkyReflection(float3 direction)
{
    float up = saturate(direction.y);
    return lerp(float3(0.52, 0.66, 0.73), float3(0.075, 0.23, 0.43), sqrt(up));
}

float3 AddRippleNormal(float3 N, float2 baseXZ, float time)
{
    // 기하를 움직이지 않는 작은 표면 방향 변화. PS에서 거리에 따라 제거한다.
    float a = dot(baseXZ, float2(2.8, 1.9)) - time * 2.1;
    float b = dot(baseXZ, float2(-1.6, 3.7)) - time * 1.6;
    float2 slope = 0.018 * float2(2.8, 1.9) * cos(a) + 0.012 * float2(-1.6, 3.7) * cos(b);
    float3 T = normalize(float3(N.y, -N.x, 0));
    float3 B = normalize(cross(T, N));
    return normalize(N - slope.x * T - slope.y * B);
}

float3 ShadeWater(float3 worldPosition, float3 normal, float3 cameraPosition)
{
    float3 N = normalize(normal);
    float3 V = normalize(cameraPosition - worldPosition);
    float3 L = normalize(sunDirectionAndExposure.xyz); // 표면에서 태양을 향하는 방향
    float ndv = saturate(dot(N, V));
    float fresnel = 0.02 + 0.98 * pow(1 - ndv, 5); // Schlick 근사, 물의 F0 ≈ 0.02
    float3 reflectedSky = SkyReflection(reflect(-V, N));
    float3 body = waterColorAndRoughness.rgb * (0.5 + 0.5 * saturate(dot(N, L)));
    float roughness = waterColorAndRoughness.w;
    float exponent = lerp(480, 24, roughness);
    float3 H = normalize(L + V);
    float highlight = pow(saturate(dot(N, H)), exponent) * saturate(dot(N, L));
    return lerp(body, reflectedSky, fresnel) + float3(1, 0.88, 0.65) * highlight * 0.9;
}
#endif
