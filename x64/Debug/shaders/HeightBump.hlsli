// heights: 왼쪽, 오른쪽, 위쪽(V-), 아래쪽(V+)의 R 채널 값.
// tangentU/V: 원래 UV가 1 증가할 때의 월드 위치 변화량.
float3 HeightBumpNormal(float4 heights, float2 texelUV, float tiling, float heightScale, float3 tangentU,
                        float3 tangentV)
{
    // 중앙차분: 높이 차이 / 두 샘플 사이 거리.
    // 텍스처 UV의 기울기를 원래 UV 기준으로 바꾸기 위해 tiling을 곱한다.
    float dHeightDU = (heights.y - heights.x) / (2.0 * texelUV.x) * tiling;
    float dHeightDV = (heights.w - heights.z) / (2.0 * texelUV.y) * tiling;

    // 높이값 1을 heightScale 미터로 해석한다. 실제 정점은 이동하지 않는다.
    float3 up = float3(0.0, 1.0, 0.0);
    float3 bumpedU = tangentU + up * (dHeightDU * heightScale);
    float3 bumpedV = tangentV + up * (dHeightDV * heightScale);

    // 이번 메쉬는 U가 +X, V가 -Z이므로 U × V가 위쪽을 향한다.
    return normalize(cross(bumpedU, bumpedV));
}
