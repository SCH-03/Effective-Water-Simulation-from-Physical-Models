// 학습 1단계: 위치 하나 → 카메라 변환 → 상수색.
// 파도/노멀/조명/텍스처 코드는 의도적으로 없다.
cbuffer PlaneFrame : register(b0)
{
    row_major float4x4 viewProjection;
};

float4 VSMain(float3 position : POSITION) : SV_POSITION
{
    // 네 정점의 위치는 이미 월드 좌표다(world 행렬은 identity).
    // w=1은 '점'을 나타낸다. CPU view*projection 행렬을 전치 없이 사용한다.
    return mul(float4(position, 1.0), viewProjection);
}

float4 PSMain() : SV_TARGET
{
    // 이번 단계는 빛 계산 없이 선택한 화면 표시용 RGB를 그대로 기록한다.
    // 선형 조명 계산과 sRGB 인코딩은 재질 학습 단계에서 다시 연결한다.
    return float4(0.8, 0.0, 0.0, 1.0);
}
