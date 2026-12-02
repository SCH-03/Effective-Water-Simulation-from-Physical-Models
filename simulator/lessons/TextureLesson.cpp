#include "TextureLesson.h"
#include "../ocean/OceanMesh.h"
#include "../graphics/Shader.h"
#include "../graphics/TgaImage.h"
#include <cstring>

using Microsoft::WRL::ComPtr;

void TextureLesson::ReloadShaders(ID3D11Device* device, const std::filesystem::path& shaders)
{
    // 셰이더 경로에 사용할 메인 함수의 이름을 버전과 함께 컴파일러에게 넘겨준다.
    const auto vertexCode = CompileShader(shaders / L"TextureLesson.hlsl", "VSMain", "vs_5_0");
    const auto waveCode = CompileShader(shaders / L"TextureLesson.hlsl", "VSGerstner", "vs_5_0");
    const auto textureCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSTexture", "ps_5_0");
    const auto uvCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSUV", "ps_5_0");
    const auto scrollCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSScroll", "ps_5_0");
    const auto scrollUVCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSScrollUV", "ps_5_0");
    const auto bumpCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSBumpLighting", "ps_5_0");
    const auto bumpHeightCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSBumpHeight", "ps_5_0");
    const auto bumpNormalCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSBumpNormal", "ps_5_0");
    const auto specularCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSSpecularLighting", "ps_5_0");
    const auto fresnelCode = CompileShader(shaders / L"TextureLesson.hlsl", "PSFresnelLighting", "ps_5_0");
    const auto reflectanceCode =
        CompileShader(shaders / L"TextureLesson.hlsl", "PSFresnelReflectance", "ps_5_0");

    // 컴파일 한 셰이더 코드를 저장
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> texture, uv, scroll, scrollUV;
    ComPtr<ID3D11PixelShader> bump, bumpHeight, bumpNormal;
    ComPtr<ID3D11PixelShader> specular;
    ComPtr<ID3D11PixelShader> fresnel, reflectance;
    ThrowIfFailed(device->CreateVertexShader(vertexCode->GetBufferPointer(), vertexCode->GetBufferSize(),
                                             nullptr, &vertex),
                  "Texture lesson VS");
    ThrowIfFailed(device->CreatePixelShader(textureCode->GetBufferPointer(), textureCode->GetBufferSize(),
                                            nullptr, &texture),
                  "Texture lesson PS");
    ThrowIfFailed(
        device->CreatePixelShader(uvCode->GetBufferPointer(), uvCode->GetBufferSize(), nullptr, &uv),
        "Texture lesson UV debug PS");
    ThrowIfFailed(device->CreatePixelShader(scrollCode->GetBufferPointer(), scrollCode->GetBufferSize(),
                                            nullptr, &scroll),
                  "Scroll lesson PS");
    ThrowIfFailed(device->CreatePixelShader(scrollUVCode->GetBufferPointer(), scrollUVCode->GetBufferSize(),
                                            nullptr, &scrollUV),
                  "Scroll lesson UV PS");
    ThrowIfFailed(
        device->CreatePixelShader(bumpCode->GetBufferPointer(), bumpCode->GetBufferSize(), nullptr, &bump),
        "Bump lighting PS");
    ThrowIfFailed(device->CreatePixelShader(bumpHeightCode->GetBufferPointer(),
                                            bumpHeightCode->GetBufferSize(), nullptr, &bumpHeight),
                  "Bump height PS");
    ThrowIfFailed(device->CreatePixelShader(bumpNormalCode->GetBufferPointer(),
                                            bumpNormalCode->GetBufferSize(), nullptr, &bumpNormal),
                  "Bump normal PS");

    ThrowIfFailed(device->CreatePixelShader(specularCode->GetBufferPointer(), specularCode->GetBufferSize(),
                                            nullptr, &specular),
                  "Specular lesson PS");

    ThrowIfFailed(device->CreatePixelShader(fresnelCode->GetBufferPointer(), fresnelCode->GetBufferSize(),
                                            nullptr, &fresnel),
                  "Fresnel lesson PS");
    ThrowIfFailed(device->CreatePixelShader(reflectanceCode->GetBufferPointer(),
                                            reflectanceCode->GetBufferSize(), nullptr, &reflectance),
                  "Fresnel reflectance PS");

    // 인풋레이아웃 생성
    // CPU 구조체의 position/uv와 VS의 POSITION/TEXCOORD를 대응시킨다.
    ComPtr<ID3D11InputLayout> layout;
    const D3D11_INPUT_ELEMENT_DESC elements[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0}};
    ThrowIfFailed(device->CreateInputLayout(elements, 2, vertexCode->GetBufferPointer(),
                                            vertexCode->GetBufferSize(), &layout),
                  "Texture lesson layout");

    // 생성 정보 덮어쓰기
    ComPtr<ID3D11VertexShader> waveVertex;
    ComPtr<ID3D11InputLayout> waveLayout;
    ThrowIfFailed(device->CreateVertexShader(waveCode->GetBufferPointer(), waveCode->GetBufferSize(),
                                             nullptr, &waveVertex), "Gerstner lesson VS");
    // 격자 VS는 POSITION만 읽고 UV를 직접 만든다.
    ThrowIfFailed(device->CreateInputLayout(elements, 1, waveCode->GetBufferPointer(),
                                            waveCode->GetBufferSize(), &waveLayout), "Gerstner lesson layout");
    waveVS_ = waveVertex;
    waveLayout_ = waveLayout;
    vs_ = vertex;
    texturePS_ = texture;
    uvPS_ = uv;
    scrollPS_ = scroll;
    scrollUVPS_ = scrollUV;
    layout_ = layout;
    bumpPS_ = bump;
    bumpHeightPS_ = bumpHeight;
    bumpNormalPS_ = bumpNormal;
    specularPS_ = specular;
    fresnelPS_ = fresnel;
    reflectancePS_ = reflectance;
}

void TextureLesson::Initialize(ID3D11Device* device, ID3D11DeviceContext* context,
                               const std::filesystem::path& shaders, const std::filesystem::path& imagePath)
{
    ReloadShaders(device, shaders);
    const auto plane = BuildLessonPlane(); // 사용자가 바꾼 위치/높이는 그대로 사용
    const TextureLessonVertex vertices[] = {{plane.vertices[0].position, {0, 1}},
                                            {plane.vertices[1].position, {1, 1}},
                                            {plane.vertices[2].position, {0, 0}},
                                            {plane.vertices[3].position, {1, 0}}};
    D3D11_BUFFER_DESC vb{};
    vb.ByteWidth = sizeof(vertices); // 4×20 = 80바이트. 첫 수업의 48과 달라졌다.
    vb.Usage = D3D11_USAGE_IMMUTABLE;
    vb.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data{};
    data.pSysMem = vertices;
    ThrowIfFailed(device->CreateBuffer(&vb, &data, &vertices_), "Texture lesson VB");
    D3D11_BUFFER_DESC ib{};
    ib.ByteWidth = UINT(plane.indices.size() * sizeof(uint32_t));
    ib.Usage = D3D11_USAGE_IMMUTABLE;
    ib.BindFlags = D3D11_BIND_INDEX_BUFFER;
    data.pSysMem = plane.indices.data();
    ThrowIfFailed(device->CreateBuffer(&ib, &data, &indices_), "Texture lesson IB");

    const auto grid = BuildOceanGrid(128, 200.0f);
    gridIndexCount_ = static_cast<UINT>(grid.indices.size());
    vb.ByteWidth = static_cast<UINT>(grid.vertices.size() * sizeof(OceanVertex));
    data.pSysMem = grid.vertices.data();
    ThrowIfFailed(device->CreateBuffer(&vb, &data, &gridVertices_), "Gerstner lesson VB");
    ib.ByteWidth = gridIndexCount_ * sizeof(uint32_t);
    data.pSysMem = grid.indices.data();
    ThrowIfFailed(device->CreateBuffer(&ib, &data, &gridIndices_), "Gerstner lesson IB");

    D3D11_BUFFER_DESC cb{};
    cb.ByteWidth = sizeof(TextureLessonFrame);
    cb.Usage = D3D11_USAGE_DYNAMIC;
    cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ThrowIfFailed(device->CreateBuffer(&cb, nullptr, &frame_), "Texture lesson camera CB");

    const auto pixels = LoadTgaRgba(imagePath);
    D3D11_TEXTURE2D_DESC texture{};
    texture.Width = pixels.width;
    texture.Height = pixels.height;
    texture.MipLevels = 0;
    texture.ArraySize = 1;                       // 전체 mip 체인 생성
    texture.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // 높이 데이터: sRGB 변환하지 않음
    texture.SampleDesc.Count = 1;
    texture.Usage = D3D11_USAGE_DEFAULT;
    texture.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    texture.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

    ComPtr<ID3D11Texture2D> resource;
    ThrowIfFailed(device->CreateTexture2D(&texture, nullptr, &resource), "Texture lesson image");
    context->UpdateSubresource(resource.Get(), 0, nullptr, pixels.rgba.data(), pixels.width * 4, 0);
    ThrowIfFailed(device->CreateShaderResourceView(resource.Get(), nullptr, &image_),
                  "Texture lesson image SRV");
    context->GenerateMips(image_.Get()); // 축소된 화면에서 고주파 요철의 깜빡임을 줄임

    D3D11_SAMPLER_DESC sampling{};
    sampling.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampling.AddressU = sampling.AddressV = sampling.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sampling.MaxLOD = D3D11_FLOAT32_MAX;
    sampling.MaxAnisotropy = 1;
    sampling.ComparisonFunc = D3D11_COMPARISON_NEVER;
    ThrowIfFailed(device->CreateSamplerState(&sampling, &sampler_), "Texture lesson sampler");

    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_BACK;
    raster.DepthClipEnable = TRUE;
    ThrowIfFailed(device->CreateRasterizerState(&raster, &solid_), "Texture lesson solid");
    raster.FillMode = D3D11_FILL_WIREFRAME;
    ThrowIfFailed(device->CreateRasterizerState(&raster, &wire_), "Texture lesson wire");
    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthEnable = TRUE;
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depth.DepthFunc = D3D11_COMPARISON_LESS;
    ThrowIfFailed(device->CreateDepthStencilState(&depth, &depth_), "Texture lesson depth");
    D3D11_BLEND_DESC blend{};
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ThrowIfFailed(device->CreateBlendState(&blend, &blend_), "Texture lesson blend");
}

void TextureLesson::Draw(ID3D11DeviceContext* context, const DirectX::XMFLOAT4X4& viewProjection,
                         const DirectX::XMFLOAT3& cameraPosition, bool wireframe, bool showUV, bool scrolling,
                         float timeSeconds, bool bumpMapping, unsigned bumpDisplay, LessonLighting lighting,
                         LessonSurface surface)
{
    TextureLessonFrame values{};
    values.viewProjection = viewProjection;
    values.scrollTimeSpeedTiling = {scrolling ? timeSeconds : 0.0f, 0.08f, 0.02f, 4.0f};
    values.cameraPositionAndLayers = {cameraPosition.x, cameraPosition.y, cameraPosition.z,
                                      static_cast<float>(surface)};
    D3D11_MAPPED_SUBRESOURCE mapped{};
    ThrowIfFailed(context->Map(frame_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped),
                  "Texture lesson camera update");
    memcpy(mapped.pData, &values, sizeof(values));
    context->Unmap(frame_.Get(), 0);

    bool useWaves = surface == LessonSurface::Gerstner;
    UINT stride = useWaves ? sizeof(OceanVertex) : sizeof(TextureLessonVertex);
    UINT offset = 0;
    auto* vb = useWaves ? gridVertices_.Get() : vertices_.Get();
    auto* ib = useWaves ? gridIndices_.Get() : indices_.Get();
    auto* cb = frame_.Get();

    context->IASetInputLayout(useWaves ? waveLayout_.Get() : layout_.Get());
    context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
    context->IASetIndexBuffer(ib, DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(useWaves ? waveVS_.Get() : vs_.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, &cb);

    context->HSSetShader(nullptr, nullptr, 0);
    context->DSSetShader(nullptr, nullptr, 0);
    context->GSSetShader(nullptr, nullptr, 0);

    context->RSSetState(wireframe ? wire_.Get() : solid_.Get());

    auto* pixelShader = scrolling ? (showUV ? scrollUVPS_.Get() : scrollPS_.Get())
                                  : (showUV ? uvPS_.Get() : texturePS_.Get());
    if (bumpMapping)
    {
        pixelShader = bumpPS_.Get();
        if (lighting == LessonLighting::Specular)
            pixelShader = specularPS_.Get();
        else if (lighting == LessonLighting::Fresnel)
            pixelShader = fresnelPS_.Get();
        if (bumpDisplay == 1)
            pixelShader = bumpHeightPS_.Get();
        else if (bumpDisplay == 2)
            pixelShader = bumpNormalPS_.Get();
        else if (bumpDisplay == 3)
            pixelShader = reflectancePS_.Get();
    }
    context->PSSetShader(pixelShader, nullptr, 0);
    // VS에 연결했다고 PS에서도 읽을 수 있는 것은 아니다. b0를 각각 연결한다.
    context->PSSetConstantBuffers(0, 1, &cb);

    auto* image = image_.Get();
    auto* sampler = sampler_.Get();
    context->PSSetShaderResources(0, 1, &image); // HLSL t0
    context->PSSetSamplers(0, 1, &sampler);      // HLSL s0
    context->OMSetDepthStencilState(depth_.Get(), 0);
    context->OMSetBlendState(blend_.Get(), nullptr, 0xffffffff);
    context->DrawIndexed(useWaves ? gridIndexCount_ : 6, 0, 0);
    // 다음 패스에 이미지 바인딩을 남기지 않는다.
    ID3D11ShaderResourceView* empty = nullptr;
    context->PSSetShaderResources(0, 1, &empty);
}
