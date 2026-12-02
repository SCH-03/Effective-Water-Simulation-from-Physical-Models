cbuffer TextureFrame : register(b0)
{
    row_major float4x4 viewProjection;
    float4 scrollTimeSpeedTiling;   // 초, U속도, V속도, 반복 수
    float4 cameraPositionAndLayers; // xyz: 월드 카메라 위치, w: 한 층(0), 두 층(1), 두 층 + 파도(2)
};

#include "TextureScroll.hlsli"
#include "HeightBump.hlsli"
#include "LessonSpecular.hlsli"
#include "WaterFresnel.hlsli"
#include "GerstnerWave.hlsli"

Texture2D heightImage : register(t0);
SamplerState heightSampler : register(s0);

struct PlaneOutput
{
    float4 clipPosition : SV_POSITION;
    float2 uv : TEXCOORD0;
    float3 worldPosition : TEXCOORD1;
    float3 waveTangentU : TEXCOORD2;
    float3 waveTangentV : TEXCOORD3;
};

PlaneOutput VSMain(float3 position : POSITION, float2 uv : TEXCOORD0)
{
    PlaneOutput output = (PlaneOutput)0;
    output.clipPosition = mul(float4(position, 1), viewProjection);
    output.uv = uv;                  // 삼각형 내부의 값은 rasterizer가 보간한다.
    output.worldPosition = position; // 이번 메쉬의 위치는 이미 월드 좌표다.
    return output;
}

PlaneOutput VSGerstner(float3 position : POSITION)
{
    const float metersPerUV = 20.0;
    const float amplitude = 0.8;
    const float wavelength = 10.0;
    const float steepness = 0.65;
    GerstnerWave wave = SampleGerstner(position.xz, scrollTimeSpeedTiling.x, float2(0.8, 0.6),
                                       amplitude, wavelength, steepness, 0.0);

    PlaneOutput output;
    output.worldPosition = position + wave.displacement;
    output.clipPosition = mul(float4(output.worldPosition, 1.0), viewProjection);
    // 변형 전 좌표에서 UV를 만든다. +U는 +X, +V는 -Z다.
    output.uv = float2(position.x, -position.z) / metersPerUV + 0.5;
    output.waveTangentU = metersPerUV * (float3(1, 0, 0) + wave.derivativeX);
    output.waveTangentV = -metersPerUV * (float3(0, 0, 1) + wave.derivativeZ);
    return output;
}

float4 PSTexture(PlaneOutput input) : SV_TARGET
{
    float2 tiledUV = input.uv * 4.0; // 0..1 밖의 좌표는 sampler의 WRAP/CLAMP 영향을 받음
    float4 pixel = heightImage.Sample(heightSampler, tiledUV);

    // 원본의 R 채널에 높이값이 있고 G/B는 0이므로 붉은색 패턴으로 표시된다.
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

// 7번은 시간 0, 8번은 누적 시간을 받아 같은 PS로 정지/이동 표면을 그린다.
static const float BumpHeightScale = 0.08; // 합쳐진 높이값 1.0을 8cm로 해석

struct BumpLayerSample
{
    float height;
    float2 baseGradient;
};

struct BumpSurfaceSample
{
    float height;
    float2 baseGradient;
};

// 회전된 텍스처 UV에서 높이와, 원래 UV 기준의 두 방향 기울기를 구한다.
BumpLayerSample SampleBumpLayer(float2 baseUV, float seconds, float tiling, float2 velocity, float cosine,
                                float sine, float weight)
{
    uint width, height;
    heightImage.GetDimensions(width, height);
    float2 texelUV = 1.0 / float2(width, height);

    // baseUV = u x (1, 0) + v x (0, 1)
    // 회전 추가
    // (1, 0) -> (cosθ, sinθ)  (0, 1) -> (cosθ + 90, sinθ + 90) -> (-sinθ, cosθ)
    // 따라서, baseUV = u x (cosθ, sinθ) + v x (-sinθ, cosθ)
    float2 rotatedUV = float2(cosine * baseUV.x - sine * baseUV.y, sine * baseUV.x + cosine * baseUV.y);
    float2 sampleUV = rotatedUV * tiling + velocity * seconds;

    float center = heightImage.Sample(heightSampler, sampleUV).r;
    float left = heightImage.Sample(heightSampler, sampleUV - float2(texelUV.x, 0.0)).r;
    float right = heightImage.Sample(heightSampler, sampleUV + float2(texelUV.x, 0.0)).r;
    float top = heightImage.Sample(heightSampler, sampleUV - float2(0.0, texelUV.y)).r;
    float bottom = heightImage.Sample(heightSampler, sampleUV + float2(0.0, texelUV.y)).r;

    // 먼저 회전된 텍스처 축에서의 기울기를 구한다.
    float2 layerGradient = float2((right - left) / (2.0 * texelUV.x), (bottom - top) / (2.0 * texelUV.y));

    // 회전과 타일링을 역으로 반영해 원래 UV의 U/V 기울기로 바꾼다.
    float2 baseGradient = tiling * float2(cosine * layerGradient.x + sine * layerGradient.y,
                                          -sine * layerGradient.x + cosine * layerGradient.y);

    BumpLayerSample sample;
    sample.height = center * weight;
    sample.baseGradient = baseGradient * weight;
    return sample;
}

BumpSurfaceSample ReadBumpSurface(PlaneOutput input)
{
    float seconds = scrollTimeSpeedTiling.x;
    BumpSurfaceSample surface;

    if (cameraPositionAndLayers.w > 0.5)
    {
        // 같은 이미지를 53도 회전해 더 촘촘하고 다른 방향으로 이동하는 두 번째 층.
        BumpLayerSample largeLayer = SampleBumpLayer(input.uv, seconds, scrollTimeSpeedTiling.w,
                                                     scrollTimeSpeedTiling.yz, 1.0, 0.0, 0.68);
        BumpLayerSample smallLayer =
            SampleBumpLayer(input.uv, seconds, 10.5, float2(-0.055, 0.045), 0.6, 0.8, 0.32);
        surface.height = largeLayer.height + smallLayer.height;
        surface.baseGradient = largeLayer.baseGradient + smallLayer.baseGradient;
    }
    else
    {
        BumpLayerSample layer = SampleBumpLayer(input.uv, seconds, scrollTimeSpeedTiling.w,
                                                scrollTimeSpeedTiling.yz, 1.0, 0.0, 1.0);
        surface.height = layer.height;
        surface.baseGradient = layer.baseGradient;
    }

    return surface;
}

float3 ReadBumpNormal(PlaneOutput input)
{
    BumpSurfaceSample surface = ReadBumpSurface(input);

    if (cameraPositionAndLayers.w == 2.0)
    {
        // F8의 접선에는 큰 파도의 경사가 이미 들어 있다.
        return HeightBumpNormalFromGradient(surface.baseGradient, BumpHeightScale,
                                            input.waveTangentU, input.waveTangentV);
    }

    // 픽셀 이웃의 위치/UV 변화에서 실제 삼각형의 UV 접선을 구한다.
    // 꼭짓점 높이를 바꾸어도 원래 삼각형의 기울기가 반영된다.
    float3 positionDX = ddx(input.worldPosition);
    float3 positionDY = ddy(input.worldPosition);
    float2 uvDX = ddx(input.uv);
    float2 uvDY = ddy(input.uv);
    float determinant = uvDX.x * uvDY.y - uvDX.y * uvDY.x;
    float3 tangentU = (positionDX * uvDY.y - positionDY * uvDX.y) / determinant;
    float3 tangentV = (positionDY * uvDX.x - positionDX * uvDY.x) / determinant;

    return HeightBumpNormalFromGradient(surface.baseGradient, BumpHeightScale, tangentU, tangentV);
}

float4 PSBumpHeight(PlaneOutput input) : SV_TARGET
{
    float height = ReadBumpSurface(input).height;
    return float4(height, height, height, 1.0);
}

float4 PSBumpNormal(PlaneOutput input) : SV_TARGET
{
    float3 normal = ReadBumpNormal(input);
    // 방향의 -1..1을 화면에 표시할 0..1로 바꾼다.
    return float4(normal * 0.5 + 0.5, 1.0);
}

float3 BumpDiffuseColor(float3 normal)
{
    float3 toLight = normalize(float3(-0.45, 0.72, 0.38));
    float diffuse = saturate(dot(normal, toLight));
    float3 waterColor = float3(0.02, 0.22, 0.30);
    return waterColor * (0.15 + 0.85 * diffuse);
}

float4 DisplayLessonColor(float3 linearColor)
{
    // 현재 RTV는 UNORM이므로 선형 조명 결과를 여기서 한 번 sRGB로 인코딩한다.
    float3 displayColor =
        lerp(12.92 * linearColor, 1.055 * pow(linearColor, 1.0 / 2.4) - 0.055, step(0.0031308, linearColor));
    return float4(displayColor, 1.0);
}

float4 PSBumpLighting(PlaneOutput input) : SV_TARGET
{
    float3 normal = ReadBumpNormal(input);
    return DisplayLessonColor(BumpDiffuseColor(normal));
}

// 9번 모드: 기존 확산광에 카메라 방향에 따라 달라지는 흰색 정반사를 더한다.
float4 PSSpecularLighting(PlaneOutput input) : SV_TARGET
{
    float3 normal = ReadBumpNormal(input);
    float3 toLight = normalize(float3(-0.45, 0.72, 0.38));
    float3 toView = normalize(cameraPositionAndLayers.xyz - input.worldPosition);

    float shininess = 64.0; // 높을수록 반짝임이 좁아진다.
    float strength = 0.75;
    float specular = BlinnPhongSpecular(normal, toLight, toView, shininess);
    float3 linearColor = BumpDiffuseColor(normal) + float3(1.0, 1.0, 1.0) * specular * strength;
    return DisplayLessonColor(linearColor);
}

// 환경 반사에 사용할 시선 기준 반사율을 데이터 값 그대로 표시한다.
float4 PSFresnelReflectance(PlaneOutput input) : SV_TARGET
{
    float3 normal = ReadBumpNormal(input);
    float3 toView = normalize(cameraPositionAndLayers.xyz - input.worldPosition);
    float reflectance = SchlickFresnel(dot(normal, toView), WaterF0);
    return float4(reflectance, reflectance, reflectance, 1.0);
}

float4 PSFresnelLighting(PlaneOutput input) : SV_TARGET
{
    float3 normal = ReadBumpNormal(input);
    float3 toLight = normalize(float3(-0.45, 0.72, 0.38));
    float3 toView = normalize(cameraPositionAndLayers.xyz - input.worldPosition);

    // N·V: 환경 반사와 수면 기본색을 나누는 간단한 시선 기준 가중치.
    float viewFresnel = SchlickFresnel(dot(normal, toView), WaterF0);

    // V·H: 직접광이 반사되는 미세면에 대한 입사각. N·V와 구분한다.
    float3 halfway = toLight + toView;
    halfway *= rsqrt(max(dot(halfway, halfway), 0.000001));
    float directFresnel = SchlickFresnel(dot(toView, halfway), WaterF0);
    float highlight = BlinnPhongSpecular(normal, toLight, toView, 64.0);

    float3 surfaceColor = BumpDiffuseColor(normal) * (1.0 - viewFresnel);
    float3 directReflection = float3(1.0, 1.0, 1.0) * highlight * 0.75 * directFresnel;
    // 환경 반사색은 새로 만들지 않는다. 엔진의 선형 환경 반사 결과와 연결한다.
    return DisplayLessonColor(surfaceColor + directReflection);
}
