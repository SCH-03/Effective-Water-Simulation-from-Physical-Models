#include "D3D11Renderer.h"
#include "Shader.h"
#include <d3d11sdklayers.h>
#include <wincodec.h>
#include <vector>
#include <stdexcept>
#include <cmath>

using Microsoft::WRL::ComPtr;

void D3D11Renderer::Initialize(HWND window)
{
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1; // 색상/깊이의 sample count를 동일하게 사용한다.
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.OutputWindow = window;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    const D3D_FEATURE_LEVEL requested[] = {D3D_FEATURE_LEVEL_11_0};
    D3D_FEATURE_LEVEL actual{};
    HRESULT hr = E_FAIL;
    // Debug Layer가 설치되지 않은 시스템에서도 실행. 검사 결과에 사용 여부를 기록.
    for (auto driver : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP})
    {
        UINT flags = D3D11_CREATE_DEVICE_DEBUG;
        hr = D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr, flags, requested, 1, D3D11_SDK_VERSION,
                                           &desc, &swapChain_, &device_, &actual, &context_);
        if (hr == DXGI_ERROR_SDK_COMPONENT_MISSING)
        {
            flags = 0;
            hr = D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr, flags, requested, 1,
                                               D3D11_SDK_VERSION, &desc, &swapChain_, &device_, &actual,
                                               &context_);
        }
        if (SUCCEEDED(hr))
        {
            debugLayerEnabled_ = (flags != 0);
            isWarp_ = (driver == D3D_DRIVER_TYPE_WARP);
            break;
        }
    }
    ThrowIfFailed(hr, "Create D3D11 device and swap chain");
    ComPtr<IDXGIFactory> factory;
    ThrowIfFailed(swapChain_->GetParent(IID_PPV_ARGS(&factory)), "Get DXGI factory");
    ThrowIfFailed(factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER), "Disable Alt+Enter");
    RECT client{};
    GetClientRect(window, &client);
    Resize(UINT(client.right), UINT(client.bottom));
}

void D3D11Renderer::Resize(UINT width, UINT height)
{
    width_ = width;
    height_ = height;
    if (!swapChain_ || !width || !height)
        return; // 최소화 중에는 0 크기 텍스처 생성 금지.
    context_->OMSetRenderTargets(0, nullptr, nullptr);
    colorTarget_.Reset();
    depthTarget_.Reset(); // ResizeBuffers 전 back buffer 참조 해제
    ThrowIfFailed(swapChain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0), "ResizeBuffers");
    ComPtr<ID3D11Texture2D> backBuffer;
    ThrowIfFailed(swapChain_->GetBuffer(0, IID_PPV_ARGS(&backBuffer)), "Get back buffer");
    ThrowIfFailed(device_->CreateRenderTargetView(backBuffer.Get(), nullptr, &colorTarget_), "Create RTV");
    D3D11_TEXTURE2D_DESC depth{};
    depth.Width = width;
    depth.Height = height;
    depth.MipLevels = 1;
    depth.ArraySize = 1;
    depth.Format = DXGI_FORMAT_D32_FLOAT;
    depth.SampleDesc.Count = 1;
    depth.Usage = D3D11_USAGE_DEFAULT;
    depth.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    ComPtr<ID3D11Texture2D> texture;
    ThrowIfFailed(device_->CreateTexture2D(&depth, nullptr, &texture), "Create depth texture");
    ThrowIfFailed(device_->CreateDepthStencilView(texture.Get(), nullptr, &depthTarget_), "Create DSV");
}

bool D3D11Renderer::BeginFrame()
{
    if (!width_ || !height_)
        return false;
    auto* color = colorTarget_.Get();
    // OM: 어느 텍스처에 색/깊이를 기록할지 선택한다.
    context_->OMSetRenderTargets(1, &color, depthTarget_.Get());
    // NDC를 화면 픽셀로 매핑. 깊이는 일반적인 [0,1].
    D3D11_VIEWPORT viewport{0, 0, float(width_), float(height_), 0, 1};
    context_->RSSetViewports(1, &viewport);
    const float clear[] = {0.748379f, 0.832284f, 0.870344f, 1}; // 가장자리와 같은 sRGB
    context_->ClearRenderTargetView(colorTarget_.Get(), clear);
    context_->ClearDepthStencilView(depthTarget_.Get(), D3D11_CLEAR_DEPTH, 1, 0);
    return true;
}

void D3D11Renderer::Present(bool vsync)
{
    ThrowIfFailed(swapChain_->Present(vsync ? 1 : 0, 0), "Present");
}

void D3D11Renderer::CheckDebugMessages()
{
    if (!debugLayerEnabled_)
        return;
    ComPtr<ID3D11InfoQueue> queue;
    ThrowIfFailed(device_.As(&queue), "D3D11 InfoQueue");
    for (UINT64 i = 0; i < queue->GetNumStoredMessages(); ++i)
    {
        SIZE_T size = 0;
        queue->GetMessage(i, nullptr, &size);
        std::vector<unsigned char> storage(size);
        auto* message = reinterpret_cast<D3D11_MESSAGE*>(storage.data());
        ThrowIfFailed(queue->GetMessage(i, message, &size), "Read D3D11 message");
        if (message->Severity <= D3D11_MESSAGE_SEVERITY_WARNING)
            throw std::runtime_error(std::string("D3D11 warning/error: ") + message->pDescription);
    }
    queue->ClearStoredMessages();
}

void D3D11Renderer::SaveCapture(const std::filesystem::path& file, float minimumCoverageFraction)
{
    ComPtr<ID3D11Texture2D> backBuffer, staging;
    ThrowIfFailed(swapChain_->GetBuffer(0, IID_PPV_ARGS(&backBuffer)), "Capture back buffer");
    D3D11_TEXTURE2D_DESC desc{};
    backBuffer->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;
    ThrowIfFailed(device_->CreateTexture2D(&desc, nullptr, &staging), "Create capture staging");
    context_->CopyResource(staging.Get(), backBuffer.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    ThrowIfFailed(context_->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped), "Map capture");
    std::vector<BYTE> pixels(size_t(width_) * height_ * 4);
    for (UINT y = 0; y < height_; ++y)
        memcpy(pixels.data() + size_t(y) * width_ * 4,
               static_cast<const BYTE*>(mapped.pData) + size_t(y) * mapped.RowPitch, size_t(width_) * 4);
    context_->Unmap(staging.Get(), 0);
    // winding/viewport/binding이 틀려서 수면이 전혀 안 그려지는 경우를 탐지한다.
    size_t changed = 0;
    for (size_t i = 0; i < pixels.size(); i += 4)
        if (std::abs(int(pixels[i]) - 191) + std::abs(int(pixels[i + 1]) - 212) +
                std::abs(int(pixels[i + 2]) - 222) >
            24)
            ++changed;
    if (double(changed) < double(width_) * height_ * minimumCoverageFraction)
        throw std::runtime_error("Capture does not meet the visible-geometry coverage threshold.");
    std::filesystem::create_directories(file.parent_path());
    ComPtr<IWICImagingFactory> factory;
    ThrowIfFailed(
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)),
        "WIC factory");
    ComPtr<IWICStream> stream;
    ThrowIfFailed(factory->CreateStream(&stream), "WIC stream");
    ThrowIfFailed(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE), "Open PNG output");
    ComPtr<IWICBitmapEncoder> encoder;
    ThrowIfFailed(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder), "PNG encoder");
    ThrowIfFailed(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache), "Initialize PNG");
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> properties;
    ThrowIfFailed(encoder->CreateNewFrame(&frame, &properties), "PNG frame");
    ThrowIfFailed(frame->Initialize(properties.Get()), "Initialize PNG frame");
    ThrowIfFailed(frame->SetSize(width_, height_), "PNG dimensions");
    // PNG encoder는 요청한 RGBA 대신 다른 지원 형식을 반환할 수 있다.
    // 협상된 형식으로 변환한 뒤 기록한다. GPU back buffer는 계속 RGBA다.
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppRGBA;
    ThrowIfFailed(frame->SetPixelFormat(&format), "PNG format");
    ComPtr<IWICBitmap> bitmap;
    ThrowIfFailed(factory->CreateBitmapFromMemory(width_, height_, GUID_WICPixelFormat32bppRGBA, width_ * 4,
                                                  UINT(pixels.size()), pixels.data(), &bitmap),
                  "Create capture bitmap");
    ComPtr<IWICFormatConverter> converter;
    ThrowIfFailed(factory->CreateFormatConverter(&converter), "Create PNG format converter");
    ThrowIfFailed(converter->Initialize(bitmap.Get(), format, WICBitmapDitherTypeNone, nullptr, 0,
                                        WICBitmapPaletteTypeCustom),
                  "Convert PNG pixels");
    ThrowIfFailed(frame->WriteSource(converter.Get(), nullptr), "Write PNG");
    ThrowIfFailed(frame->Commit(), "Commit PNG frame");
    ThrowIfFailed(encoder->Commit(), "Commit PNG");
}
