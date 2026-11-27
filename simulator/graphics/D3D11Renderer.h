#pragma once
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <filesystem>

class D3D11Renderer
{
  public:
    void Initialize(HWND window);
    void Resize(UINT width, UINT height);
    bool BeginFrame();
    void Present(bool vsync = true);
    void SaveCapture(const std::filesystem::path& file, float minimumCoverageFraction = 0.02f);
    void CheckDebugMessages();

    ID3D11Device* Device() const
    {
        return device_.Get();
    }

    ID3D11DeviceContext* Context() const
    {
        return context_.Get();
    }

    float AspectRatio() const
    {
        return height_ ? float(width_) / height_ : 1;
    }

    bool DebugLayerEnabled() const
    {
        return debugLayerEnabled_;
    }

    bool IsWarp() const
    {
        return isWarp_;
    }

  private:
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain_;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> colorTarget_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthTarget_;
    UINT width_ = 0, height_ = 0;
    bool debugLayerEnabled_ = false, isWarp_ = false;
};
