cbuffer TextureFrame : register(b0)
{
    row_major float4x4 viewProjection;
    float4 scrollTimeSpeedTiling; // 초, U속도, V속도, 반복 수
};

#include "TextureScroll.hlsli"


Texture2D heightImage : register(t0);
SamplerState heightSampler : register(s0);


struct PlaneOutput
{
    float4 clipPosition : SV_POSITION;
    float2 uv : TEXCOORD0;
};


PlaneOutput VSMain(float3 position : POSITION, float2 uv : TEXCOORD0)
{
    PlaneOutput output;
    output.clipPosition = mul(float4(position,1),viewProjection);
    output.uv = uv; // 삼각형 내부의 값은 rasterizer가 보간한다.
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
    float2 sampleUV = ScrollUV(input.uv,scrollTimeSpeedTiling);
    float4 pixel = heightImage.Sample(heightSampler, sampleUV);
    return float4(pixel.rgb, 1);
}

float4 PSScrollUV(PlaneOutput input) : SV_TARGET
{
    float2 sampleUV=ScrollUV(input.uv,scrollTimeSpeedTiling);
    // 좌표를 색으로 볼 때만 frac을 사용한다. 텍스처 샘플링은 WRAP에 맡긴다.
    return float4(frac(sampleUV),0,1);
}
