// N, L, V는 모두 월드 공간의 단위벡터다.
float BlinnPhongSpecular(float3 normal, float3 toLight, float3 toView, float shininess)
{
    // 빛이나 카메라가 표면 뒤쪽에 있으면 하이라이트를 더하지 않는다.
    if (dot(normal, toLight) <= 0.0 || dot(normal, toView) <= 0.0)
        return 0.0;

    float3 halfway = toLight + toView;
    float lengthSquared = dot(halfway, halfway);
    if (lengthSquared < 0.000001)
        return 0.0;

    halfway = halfway * rsqrt(lengthSquared);
    return pow(saturate(dot(normal, halfway)), shininess);
}
