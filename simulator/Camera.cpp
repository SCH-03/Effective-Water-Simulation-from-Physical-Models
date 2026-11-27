#include "Camera.h"
#include <algorithm>
#include <cmath>
using namespace DirectX;

void Camera::Orbit(float dx, float dy)
{
    yaw_ += dx * 0.005f;
    pitch_ = std::clamp(pitch_ + dy * 0.005f, 0.12f, 1.35f);
}

void Camera::Zoom(float steps)
{
    distance_ = std::clamp(distance_ * std::exp(-steps * 0.12f), 12.0f, 85.0f);
}

XMFLOAT3 Camera::Position() const
{
    return {distance_ * std::cos(pitch_) * std::sin(yaw_), distance_ * std::sin(pitch_),
            -distance_ * std::cos(pitch_) * std::cos(yaw_)};
}

XMMATRIX Camera::ViewProjection(float aspect) const
{
    const auto position = Position();
    return XMMatrixLookAtLH(XMLoadFloat3(&position), XMVectorZero(), XMVectorSet(0, 1, 0, 0)) *
           XMMatrixPerspectiveFovLH(XM_PIDIV4, aspect, 0.1f, 1000.0f);
}
