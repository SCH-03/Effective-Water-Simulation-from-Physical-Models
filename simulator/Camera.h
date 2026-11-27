#pragma once
#include <DirectXMath.h>

class Camera
{
  public:
    void Orbit(float dx, float dy);
    void Zoom(float wheelSteps);
    DirectX::XMFLOAT3 Position() const;
    DirectX::XMMATRIX ViewProjection(float aspect) const;

  private:
    float yaw_ = 0.6f, pitch_ = 0.32f, distance_ = 38.0f;
};
