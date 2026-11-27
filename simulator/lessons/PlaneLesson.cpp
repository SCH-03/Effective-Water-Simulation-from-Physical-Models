#include "PlaneLesson.h"
#include "../ocean/OceanMesh.h"
#include "../graphics/Shader.h"
#include <cstring>

using Microsoft::WRL::ComPtr;

void PlaneLesson::ReloadShaders(ID3D11Device* device, const std::filesystem::path& shaders)
{
    auto vertexCode = CompileShader(shaders / L"PlaneLesson.hlsl", "VSMain", "vs_5_0");
    auto pixelCode = CompileShader(shaders / L"PlaneLesson.hlsl", "PSMain", "ps_5_0");
    ComPtr<ID3D11VertexShader> vertexShader;
    ComPtr<ID3D11PixelShader> pixelShader;
    ComPtr<ID3D11InputLayout> inputLayout;
    ThrowIfFailed(device->CreateVertexShader(vertexCode->GetBufferPointer(), vertexCode->GetBufferSize(),
                                             nullptr, &vertexShader),
                  "Lesson VS");
    ThrowIfFailed(device->CreatePixelShader(pixelCode->GetBufferPointer(), pixelCode->GetBufferSize(),
                                            nullptr, &pixelShader),
                  "Lesson PS");

    // 버퍼의 바이트 해석 약속. POSITION이라는 입력에 float 3개를 전달한다.
    // slot=0, 정점 내부 offset=0, 정점마다 하나씩 읽는다.
    const D3D11_INPUT_ELEMENT_DESC position = {
        "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0};
    ThrowIfFailed(device->CreateInputLayout(&position, 1, vertexCode->GetBufferPointer(),
                                            vertexCode->GetBufferSize(), &inputLayout),
                  "Lesson layout");
    // 전부 성공한 다음 교체하므로 F5 실패 시 기존 셰이더가 유지된다.
    vs_ = vertexShader;
    ps_ = pixelShader;
    layout_ = inputLayout;
}

void PlaneLesson::Initialize(ID3D11Device* device, const std::filesystem::path& shaders)
{
    ReloadShaders(device, shaders);
    const auto plane = BuildLessonPlane();

    // ① 위치 네 개를 GPU에 복사한다. 4개 × float3(12바이트) = 48바이트.
    D3D11_BUFFER_DESC vertexDesc{};
    vertexDesc.ByteWidth = UINT(plane.vertices.size() * sizeof(OceanVertex));
    vertexDesc.Usage = D3D11_USAGE_IMMUTABLE; // 생성 후 좌표를 다시 쓰지 않음
    vertexDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vertexData{};
    vertexData.pSysMem = plane.vertices.data();
    ThrowIfFailed(device->CreateBuffer(&vertexDesc, &vertexData, &vertices_), "Lesson VB");

    // ② 연결 번호 여섯 개. 기존 mesh 자료형에 맞춰 uint32_t를 사용한다.
    D3D11_BUFFER_DESC indexDesc{};
    indexDesc.ByteWidth = UINT(plane.indices.size() * sizeof(uint32_t));
    indexDesc.Usage = D3D11_USAGE_IMMUTABLE;
    indexDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA indexData{};
    indexData.pSysMem = plane.indices.data();
    ThrowIfFailed(device->CreateBuffer(&indexDesc, &indexData, &indices_), "Lesson IB");

    // ③ 카메라는 움직일 수 있으므로 행렬만 매 프레임 갱신한다.
    // 파도 시간/노멀/텍스처는 이번 단계의 입력에 없다.
    static_assert(sizeof(DirectX::XMFLOAT4X4) == 64);
    D3D11_BUFFER_DESC frameDesc{};
    frameDesc.ByteWidth = sizeof(DirectX::XMFLOAT4X4);
    frameDesc.Usage = D3D11_USAGE_DYNAMIC;
    frameDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    frameDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ThrowIfFailed(device->CreateBuffer(&frameDesc, nullptr, &frame_), "Lesson camera CB");

    // ④ 채움/면 제거/깊이/출력 규칙을 만든다. 실제 선택은 Draw에서 한다.
    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_BACK;
    raster.FrontCounterClockwise = FALSE; // 화면상 clockwise가 앞면
    raster.DepthClipEnable = TRUE;
    ThrowIfFailed(device->CreateRasterizerState(&raster, &solid_), "Lesson solid");
    raster.FillMode = D3D11_FILL_WIREFRAME;
    ThrowIfFailed(device->CreateRasterizerState(&raster, &wire_), "Lesson wire");

    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthEnable = TRUE;
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depth.DepthFunc = D3D11_COMPARISON_LESS; // 가까운 표면을 표시
    ThrowIfFailed(device->CreateDepthStencilState(&depth, &depth_), "Lesson depth");
    D3D11_BLEND_DESC blend{};
    blend.RenderTarget[0].BlendEnable = FALSE;
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ThrowIfFailed(device->CreateBlendState(&blend, &blend_), "Lesson blend");
}

void PlaneLesson::Draw(ID3D11DeviceContext* context, const DirectX::XMFLOAT4X4& viewProjection,
                       bool wireframe)
{
    D3D11_MAPPED_SUBRESOURCE mapped{};
    ThrowIfFailed(context->Map(frame_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Lesson camera update");
    memcpy(mapped.pData, &viewProjection, sizeof(viewProjection));
    context->Unmap(frame_.Get(), 0);

    // IA: 어디서 읽는가(VB), 어떻게 읽는가(layout/stride), 어떻게 연결하는가(IB).
    UINT stride = sizeof(OceanVertex); // 다음 정점까지 12바이트
    UINT offset = 0;                   // 버퍼 처음부터 읽음
    auto* vertexBuffer = vertices_.Get();
    auto* constants = frame_.Get();
    context->IASetInputLayout(layout_.Get());
    context->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
    context->IASetIndexBuffer(indices_.Get(), DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    context->VSSetShader(vs_.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, &constants); // HLSL register(b0)
    context->HSSetShader(nullptr, nullptr, 0);
    context->DSSetShader(nullptr, nullptr, 0);
    context->GSSetShader(nullptr, nullptr, 0);
    context->RSSetState(wireframe ? wire_.Get() : solid_.Get());
    context->PSSetShader(ps_.Get(), nullptr, 0);
    // PS는 지금 상수색만 반환하므로 상수 버퍼/텍스처/샘플러가 필요 없다.
    context->OMSetDepthStencilState(depth_.Get(), 0);
    context->OMSetBlendState(blend_.Get(), nullptr, 0xffffffff);
    // 여섯 정점이 아니라 여섯 '인덱스'를 사용해 삼각형 두 개를 그린다.
    context->DrawIndexed(6, 0, 0);
}
