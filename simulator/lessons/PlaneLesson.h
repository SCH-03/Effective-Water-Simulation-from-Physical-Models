#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <filesystem>

// 창/카메라는 기존 기능을 이용하고, 평면의 생성과 그리기에만 집중한다.
class PlaneLesson
{
  public:
    void Initialize(ID3D11Device* device, const std::filesystem::path& shaders);
    void ReloadShaders(ID3D11Device* device, const std::filesystem::path& shaders);
    void Draw(ID3D11DeviceContext* context, const DirectX::XMFLOAT4X4& viewProjection, bool wireframe);

  private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertices_, indices_, frame_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vs_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> ps_;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> layout_;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> solid_, wire_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blend_;
};
