#pragma once
#include "OceanSettings.h"
#include <d3d11.h>
#include <filesystem>
#include <wrl/client.h>

class OceanRenderer
{
  public:
    void Initialize(ID3D11Device* device, const std::filesystem::path& shaderDirectory);
    void ReloadShaders(ID3D11Device* device, const std::filesystem::path& shaderDirectory);
    void Draw(ID3D11DeviceContext* context, const FrameConstants& constants, bool wireframe = false);

  private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer_, indexBuffer_, constantBuffer_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader_;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> inputLayout_;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> solidState_, wireState_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthState_;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blendState_;
    UINT indexCount_ = 0;
};
