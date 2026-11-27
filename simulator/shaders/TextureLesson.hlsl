cbuffer TextureFrame : register(b0)
{
    row_major float4x4 viewProjection;
    float4 scrollTimeSpeedTiling; // 초, U속도, V속도, 반복 수
};

#include "TextureScroll.hlsli"
#include "HeightBump.hlsli"

Texture2D heightImage : register(t0);
SamplerState heightSampler : register(s0);

struct PlaneOutput
{
    float4 clipPosition : SV_POSITION;
    float2 uv : TEXCOORD0;
    float3 worldPosition : TEXCOORD1;
};

PlaneOutput VSMain(float3 position : POSITION, float2 uv : TEXCOORD0)
{
    PlaneOutput output;
    output.clipPosition = mul(float4(position, 1), viewProjection);
    output.uv = uv;                  // 삼각형 내부의 값은 rasterizer가 보간한다.
    output.worldPosition = position; // 이번 메쉬의 위치는 이미 월드 좌표다.
    return output;
}

float4 PSTexture(PlaneOutput input) : SV_TARGET
{
    float2 tiledUV = input.uv * 4.0; // 0..1 밖의 좌표는 sampler의 WRAP/CLAMP 영향을 받음
    float4 pixel = heightImage.Sample(heightSampler, tiledUV);

    // 첫 관찰 과제: 원본 RGB를 그대로 표시한다. 왜 붉은색인지 채널을 확인해 보자.
    return float4(pixel.rgb, 1);
}

float4 PSUV(PlaneOutput input) : SV_TARGET
{
    // 텍스처를 읽지 않고 UV 자체를 색으로 본다. U=빨강, V=초록.
    return float4(input.uv, 0, 1);
}

// 6번 모드: 같은 이미지의 읽는 좌표만 시간에 따라 바꾼다.
float4 PSScroll(PlaneOutput input) : SV_TARGET
{
    float2 sampleUV = ScrollUV(input.uv, scrollTimeSpeedTiling);
    float4 pixel = heightImage.Sample(heightSampler, sampleUV);
    return float4(pixel.rgb, 1);
}

float4 PSScrollUV(PlaneOutput input) : SV_TARGET
{
    float2 sampleUV = ScrollUV(input.uv, scrollTimeSpeedTiling);
    // 좌표를 색으로 볼 때만 frac을 사용한다. 텍스처 샘플링은 WRAP에 맡긴다.
    return float4(frac(sampleUV), 0, 1);
}

// 7번 모드: 시간을 사용하지 않고, 정지한 높이맵부터 살펴본다.
static const float BumpTiling = 4.0;
static const float BumpHeightScale = 0.08; // R 값 1.0을 8cm 높이로 해석

float3 ReadBumpNormal(PlaneOutput input)
{
    uint width, height;
    heightImage.GetDimensions(width, height);       // 텍스쳐의 가로 세로값 가져오기 ex) 1k -> 1024, 1024
    float2 texelUV = 1.0 / float2(width, height);   // 텍셀 하나 크기 구하기
    float2 sampleUV = input.uv * BumpTiling;        // 이미지 타일링

    // 텍셀 단위로 현재 픽셀 기준 상하좌우의 픽셀값을 가져옴.
    float left = heightImage.Sample(heightSampler, sampleUV - float2(texelUV.x, 0.0)).r;
    float right = heightImage.Sample(heightSampler, sampleUV + float2(texelUV.x, 0.0)).r;
    float top = heightImage.Sample(heightSampler, sampleUV - float2(0.0, texelUV.y)).r;
    float bottom = heightImage.Sample(heightSampler, sampleUV + float2(0.0, texelUV.y)).r;

    // 픽셀 이웃의 위치/UV 변화에서 실제 삼각형의 UV 접선을 구한다.
    // 꼭짓점 높이를 바꾸어도 원래 삼각형의 기울기가 반영된다.
    float3 positionDX = ddx(input.worldPosition);
    float3 positionDY = ddy(input.worldPosition);
    float2 uvDX = ddx(input.uv);
    float2 uvDY = ddy(input.uv);
    float determinant = uvDX.x * uvDY.y - uvDX.y * uvDY.x;
    float3 tangentU = (positionDX * uvDY.y - positionDY * uvDX.y) / determinant;
    float3 tangentV = (positionDY * uvDX.x - positionDX * uvDY.x) / determinant;

    return HeightBumpNormal(float4(left, right, top, bottom), texelUV, BumpTiling, BumpHeightScale, tangentU, tangentV);
}

float4 PSBumpHeight(PlaneOutput input) : SV_TARGET
{
    float height = heightImage.Sample(heightSampler, input.uv * BumpTiling).r;
    return float4(height, height, height, 1.0);
}

float4 PSBumpNormal(PlaneOutput input) : SV_TARGET
{
    float3 normal = ReadBumpNormal(input);
    // 방향의 -1..1을 화면에 표시할 0..1로 바꾼다.
    return float4(normal * 0.5 + 0.5, 1.0);
}

float4 PSBumpLighting(PlaneOutput input) : SV_TARGET
{
    float3 normal = ReadBumpNormal(input);
    float3 toLight = normalize(float3(-0.45, 0.72, 0.38));
    float diffuse = saturate(dot(normal, toLight));
    float3 waterColor = float3(0.02, 0.22, 0.30);
    float3 linearColor = waterColor * (0.15 + 0.85 * diffuse);

    // 현재 RTV는 UNORM이므로 선형 조명 결과를 여기서 한 번 sRGB로 인코딩한다.
    float3 displayColor = lerp(12.92 * linearColor, 1.055 * pow(linearColor, 1.0 / 2.4) - 0.055, step(0.0031308, linearColor));
    return float4(displayColor, 1.0);
}
