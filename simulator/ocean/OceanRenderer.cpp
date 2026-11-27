#include "OceanRenderer.h"
#include "OceanMesh.h"
#include "../graphics/Shader.h"
#include <cstring>

using Microsoft::WRL::ComPtr;

void OceanRenderer::ReloadShaders(ID3D11Device* device, const std::filesystem::path& directory)
{
    // 모두 성공한 다음 교체: F5 실패 시 이전 셰이더를 보존한다.
    auto vs = CompileShader(directory / L"OceanVS.hlsl", "main", "vs_5_0");
    auto ps = CompileShader(directory / L"OceanPS.hlsl", "main", "ps_5_0");
    VerifyFrameConstantsLayout(vs.Get());
    VerifyFrameConstantsLayout(ps.Get());
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> pixel;
    ComPtr<ID3D11InputLayout> layout;
    ThrowIfFailed(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &vertex),
                  "Create Ocean VS");
    ThrowIfFailed(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &pixel),
                  "Create Ocean PS");
    const D3D11_INPUT_ELEMENT_DESC element = {
        "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0};
    ThrowIfFailed(
        device->CreateInputLayout(&element, 1, vs->GetBufferPointer(), vs->GetBufferSize(), &layout),
        "Create POSITION layout");
    vertexShader_ = vertex;
    pixelShader_ = pixel;
    inputLayout_ = layout;
}

void OceanRenderer::Initialize(ID3D11Device* device, const std::filesystem::path& directory)
{
    ReloadShaders(device, directory);

    const auto mesh = BuildOceanGrid(256, 128);
    indexCount_ = UINT(mesh.indices.size());

    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = UINT(mesh.vertices.size() * sizeof(OceanVertex));
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data{};
    data.pSysMem = mesh.vertices.data();
    ThrowIfFailed(device->CreateBuffer(&desc, &data, &vertexBuffer_), "Create ocean VB");

    desc.ByteWidth = UINT(mesh.indices.size() * sizeof(uint32_t));
    desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    data.pSysMem = mesh.indices.data();
    ThrowIfFailed(device->CreateBuffer(&desc, &data, &indexBuffer_), "Create ocean IB");

    // 매 프레임 변경되는 작은 상수 버퍼만 갱신한다.
    desc = {};
    desc.ByteWidth = sizeof(FrameConstants);
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ThrowIfFailed(device->CreateBuffer(&desc, nullptr, &constantBuffer_), "Create ocean constants");

    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_BACK;
    raster.FrontCounterClockwise = FALSE;
    raster.DepthClipEnable = TRUE;
    ThrowIfFailed(device->CreateRasterizerState(&raster, &solidState_), "Create solid rasterizer");

    raster.FillMode = D3D11_FILL_WIREFRAME;
    ThrowIfFailed(device->CreateRasterizerState(&raster, &wireState_), "Create wire rasterizer");

    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthEnable = TRUE;
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depth.DepthFunc = D3D11_COMPARISON_LESS;
    depth.StencilEnable = FALSE;
    ThrowIfFailed(device->CreateDepthStencilState(&depth, &depthState_), "Create ocean depth state");

    D3D11_BLEND_DESC blend{};
    blend.RenderTarget[0].BlendEnable = FALSE;
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ThrowIfFailed(device->CreateBlendState(&blend, &blendState_), "Create opaque output state");
}

void OceanRenderer::Draw(ID3D11DeviceContext* context, const FrameConstants& constants, bool wireframe)
{
    D3D11_MAPPED_SUBRESOURCE mapped{};

    ThrowIfFailed(context->Map(constantBuffer_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped),
                  "Map ocean constants");
    memcpy(mapped.pData, &constants, sizeof(constants));
    context->Unmap(constantBuffer_.Get(), 0);

    // IA: 바이트 해석 규칙, 정점 간격, 삼각형 연결 관계.
    UINT stride = sizeof(OceanVertex), offset = 0;
    auto* vb = vertexBuffer_.Get();
    auto* cb = constantBuffer_.Get();
    context->IASetInputLayout(inputLayout_.Get());
    context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
    context->IASetIndexBuffer(indexBuffer_.Get(), DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // VS: 파도 변형과 camera clip 변환.
    context->VSSetShader(vertexShader_.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, &cb);
    context->HSSetShader(nullptr, nullptr, 0);
    context->DSSetShader(nullptr, nullptr, 0);
    context->GSSetShader(nullptr, nullptr, 0);
    context->RSSetState(wireframe ? wireState_.Get() : solidState_.Get());

    // PS 슬롯은 VS와 별개다. 같은 b0도 각각 연결한다.
    context->PSSetShader(pixelShader_.Get(), nullptr, 0);
    context->PSSetConstantBuffers(0, 1, &cb);

    // 텍스처를 읽지 않으므로 SRV와 sampler는 필요 없다.
    context->OMSetDepthStencilState(depthState_.Get(), 0);
    context->OMSetBlendState(blendState_.Get(), nullptr, 0xffffffff);

    // Set은 상태 선택이며 실제 그리기는 여기서 시작한다.
    context->DrawIndexed(indexCount_, 0, 0);
}
