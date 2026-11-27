#ifndef TEXTURE_SCROLL
#define TEXTURE_SCROLL

float2 ScrollUV(float2 baseUV, float4 timeSpeedTiling)
{
    float seconds = timeSpeedTiling.x;
    float2 speed = timeSpeedTiling.yz; // 이미지 반복 좌표 단위 / 초
    float tiling = timeSpeedTiling.w;
    // 샘플링할 위치가 이동한다. 실제 정점 위치는 바뀌지 않는다.
    return baseUV * tiling + speed * seconds;
}
#endif
