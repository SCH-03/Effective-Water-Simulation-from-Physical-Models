#include "Frame.hlsli"
#include "WaterLighting.hlsli"

float4 main(OceanVSOutput input) : SV_TARGET
{
    // VS→PS 보간은 길이 1을 보장하지 않으므로 다시 정규화한다.
    float3 N = normalize(input.worldNormal);
    uint mode = waveControls.y;
    if (mode == 1) // 높이: 파도 형상만 관찰
    {
        float h = saturate(input.worldPosition.y * 0.18 + 0.5);
        return float4(lerp(float3(0.03, 0.08, 0.3), float3(1, 0.8, 0.15), h), 1);
    }
    if (mode == 2)
        return float4(N * 0.5 + 0.5, 1); // 방향→RGB, 재질/안개 미적용
    if (waveControls.z != 0)
    {
        float distanceToCamera = length(cameraPositionAndTime.xyz - input.worldPosition);
        float fade = 1 - smoothstep(18, 65, distanceToCamera);
        N = normalize(lerp(N, AddRippleNormal(N, input.baseXZ, cameraPositionAndTime.w), fade));
    }
    float3 color;
    if (mode == 3)
        color = ShadeWater(input.worldPosition, N, cameraPositionAndTime.xyz);
    else
        color = float3(0.035, 0.24, 0.32) *
                (0.25 + 0.75 * saturate(dot(N, normalize(sunDirectionAndExposure.xyz))));
    // 유한 격자의 가장자리를 배경색에 연결한다. 무한 바다의 대체 구현은 아님.
    float edge = smoothstep(45, 63, max(abs(input.baseXZ.x), abs(input.baseXZ.y)));
    color = lerp(color * sunDirectionAndExposure.w, float3(0.52, 0.66, 0.73), edge);
    // RTV는 UNORM: 하드웨어 sRGB 변환이 없으므로 여기서 한 번 인코딩한다.
    return float4(LinearToSRGB(color), 1);
}
