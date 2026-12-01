#include "../simulator/ocean/OceanMesh.h"
#include "../simulator/ocean/OceanSettings.h"
#include "../simulator/graphics/Shader.h"
#include "../simulator/graphics/TgaImage.h"
#include "../simulator/lessons/TextureLesson.h"
#include <d3d11.h>
#include <d3d11shader.h>
#include <wrl/client.h>
#include <iostream>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <fstream>

using namespace DirectX;
using Microsoft::WRL::ComPtr;

static void Check(bool value, const char* message)
{
    if (!value)
        throw std::runtime_error(message);
}

static bool Near(float a, float b, float tolerance = 0.002f)
{
    return std::abs(a - b) < tolerance;
}

template <class F> static void Rejects(F action)
{
    bool rejected = false;
    try
    {
        action();
    }
    catch (const std::invalid_argument&)
    {
        rejected = true;
    }
    Check(rejected, "Invalid input was accepted");
}

int wmain(int argc, wchar_t** argv)
{
    try
    {
        Check(argc == 2, "Supply shader directory");
        // 사용자가 꼭짓점 높이를 바꾸는 실습은 허용하고 XZ 범위/연결을 검사한다.
        const auto lesson = BuildLessonPlane();
        Check(lesson.vertices.size() == 4 && lesson.indices.size() == 6,
              "Lesson plane must use four vertices and two triangles");
        float planeArea = 0;
        for (const auto& vertex : lesson.vertices)
            Check(std::isfinite(vertex.position.y), "Lesson vertex height must be finite");
        for (size_t i = 0; i < lesson.indices.size(); i += 3)
        {
            const auto a = lesson.indices[i], b = lesson.indices[i + 1], c = lesson.indices[i + 2];
            Check(a < 4 && b < 4 && c < 4, "Lesson index range");
            const auto origin = XMLoadFloat3(&lesson.vertices[a].position);
            const auto cross = XMVector3Cross(XMLoadFloat3(&lesson.vertices[b].position) - origin,
                                              XMLoadFloat3(&lesson.vertices[c].position) - origin);
            Check(XMVectorGetY(cross) > 0, "Lesson top face winding");
            planeArea += XMVectorGetY(cross) * 0.5f;
        }
        Check(Near(planeArea, 400), "Lesson plane must cover 400 square meters");
        std::cout << "PASS edited lesson geometry XZ coverage and upward winding\n";
        // 독립적인 2×2 색 패턴으로 BGR 채널 순서와 이미지 원점을 검사한다.
        const auto fixturePath = ExecutableDirectory() / L"texture-fixture.tga";
        auto writeFixture = [&](unsigned char origin, const std::vector<unsigned char>& pixels)
        {
            unsigned char header[18]{};
            header[2] = 2;
            header[12] = 2;
            header[14] = 2;
            header[16] = 24;
            header[17] = origin;
            std::ofstream file(fixturePath, std::ios::binary);
            file.write(reinterpret_cast<const char*>(header), sizeof(header));
            file.write(reinterpret_cast<const char*>(pixels.data()), std::streamsize(pixels.size()));
        };
        writeFixture(0x20, {0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255});
        auto image = LoadTgaRgba(fixturePath);
        Check(image.width == 2 && image.height == 2 && image.rgba.size() == 16, "TGA dimensions");
        Check(image.rgba == std::vector<unsigned char>(
                                {255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255}),
              "TGA BGR to RGBA");
        writeFixture(0, {255, 0, 0, 255, 255, 255, 0, 0, 255, 0, 255, 0});
        const auto bottomOrigin = LoadTgaRgba(fixturePath);
        Check(bottomOrigin.rgba == image.rgba, "TGA bottom origin normalization");
        writeFixture(0x30, {0, 255, 0, 0, 0, 255, 255, 255, 255, 255, 0, 0});
        Check(LoadTgaRgba(fixturePath).rgba == image.rgba, "TGA right origin normalization");
        writeFixture(0x20, {0, 0, 255});
        bool truncated = false;
        try
        {
            LoadTgaRgba(fixturePath);
        }
        catch (const std::runtime_error&)
        {
            truncated = true;
        }
        Check(truncated, "Truncated TGA must be rejected");
        std::filesystem::remove(fixturePath);
        std::cout << "PASS texture loader channels, orientation, truncated file\n";
        const auto grid = BuildOceanGrid(256, 128.0f);
        Check(grid.vertices.size() == 66049 && grid.indices.size() == 393216, "Grid counts");
        Check(Near(grid.vertices.front().position.x, -64) && Near(grid.vertices.back().position.z, 64),
              "Grid extent");
        Check(Near(grid.vertices[1].position.x - grid.vertices[0].position.x, 0.5f), "Grid spacing");
        for (size_t i = 0; i < grid.indices.size(); i += 3)
        {
            const auto a = grid.indices[i], b = grid.indices[i + 1], c = grid.indices[i + 2];
            Check(a < grid.vertices.size() && b < grid.vertices.size() && c < grid.vertices.size(),
                  "Index range");
            auto p = XMLoadFloat3(&grid.vertices[a].position);
            auto e1 = XMLoadFloat3(&grid.vertices[b].position) - p;
            auto e2 = XMLoadFloat3(&grid.vertices[c].position) - p;
            Check(XMVectorGetY(XMVector3Cross(e1, e2)) > 0, "Top face winding");
        }
        Rejects([] { BuildOceanGrid(0, 128); });
        Rejects([] { BuildOceanGrid(256, -1); });
        std::cout << "PASS grid counts, spacing, winding, index range, invalid dimensions\n";

        auto settings = MakeDefaultOceanSettings();
        ValidateOceanSettings(settings);
        const auto original = settings;
        settings.waves[0].directionAmplitudeLength.w = 0;
        Rejects([&] { ValidateOceanSettings(settings); });
        settings = original;
        settings.waves[0].directionAmplitudeLength.x = 0;
        settings.waves[0].directionAmplitudeLength.y = 0;
        Rejects([&] { ValidateOceanSettings(settings); });
        settings = original;
        settings.waves[0].directionAmplitudeLength.z = std::numeric_limits<float>::quiet_NaN();
        Rejects([&] { ValidateOceanSettings(settings); });
        settings = original;
        settings.waveCount = 9;
        Rejects([&] { ValidateOceanSettings(settings); });
        settings = original;
        settings.waves[0].steepnessPhasePadding.x = 100;
        Rejects([&] { ValidateOceanSettings(settings); });
        settings = original;
        settings.waveCount = 1;
        settings.waves[0].directionAmplitudeLength.z = 0;
        settings.waves[0].directionAmplitudeLength.w = 1e-40f;
        Rejects([&] { ValidateOceanSettings(settings); }); // k 오버플로를 허용하면 0진폭도 NaN
        std::cout << "PASS wave input validation\n";

        WaveGPU wave{{1, 0, 2, XM_2PI}, {0.2f, 0, 0, 0}};
        auto p = EvaluateWaveReference({0, 0}, 0, wave);
        Check(Near(p.position.x, 0.4f) && Near(p.position.y, 0), "Zero phase displacement");
        p = EvaluateWaveReference({XM_PIDIV2, 0}, 0, wave);
        Check(Near(p.position.y, 2) && Near(p.tangentX.x, 0.6f) && Near(p.tangentX.y, 0), "Crest derivative");
        wave.directionAmplitudeLength.z = 0;
        p = EvaluateWaveReference({3, 4}, 1, wave);
        Check(Near(p.position.x, 3) && Near(p.position.y, 0) && Near(p.position.z, 4), "Flat wave");
        std::cout << "PASS independent single-wave fixtures\n";

        // 실제 HLSL을 실행하고 CPU 위치의 유한차분으로 구한 법선과 비교한다.
        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11DeviceContext> context;
        D3D_FEATURE_LEVEL level{};
        Check(SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0,
                                          D3D11_SDK_VERSION, &device, &level, &context)),
              "WARP device");
        const std::filesystem::path directory(argv[1]);
        {
            // 실제 HLSL을 실행한다. 기대값은 기울기가 알려진 평면에서 구한다.
            const auto code = CompileShader(directory / L"BumpValidationCS.hlsl", "main", "cs_5_0");
            ComPtr<ID3D11ComputeShader> shader;
            Check(SUCCEEDED(device->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(),
                                                        nullptr, &shader)),
                  "Bump validation CS");
            D3D11_BUFFER_DESC desc{};
            desc.ByteWidth = 8 * sizeof(XMFLOAT4);
            desc.Usage = D3D11_USAGE_DEFAULT;
            desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
            desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
            desc.StructureByteStride = sizeof(XMFLOAT4);
            ComPtr<ID3D11Buffer> result, staging;
            Check(SUCCEEDED(device->CreateBuffer(&desc, nullptr, &result)), "Bump output buffer");
            D3D11_UNORDERED_ACCESS_VIEW_DESC viewDesc{};
            viewDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
            viewDesc.Buffer.NumElements = 8;
            ComPtr<ID3D11UnorderedAccessView> view;
            Check(SUCCEEDED(device->CreateUnorderedAccessView(result.Get(), &viewDesc, &view)),
                  "Bump output view");
            desc.Usage = D3D11_USAGE_STAGING;
            desc.BindFlags = 0;
            desc.MiscFlags = 0;
            desc.StructureByteStride = 0;
            desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            Check(SUCCEEDED(device->CreateBuffer(&desc, nullptr, &staging)), "Bump staging buffer");
            auto* output = view.Get();
            context->CSSetShader(shader.Get(), nullptr, 0);
            context->CSSetUnorderedAccessViews(0, 1, &output, nullptr);
            context->Dispatch(1, 1, 1);
            ID3D11UnorderedAccessView* empty = nullptr;
            context->CSSetUnorderedAccessViews(0, 1, &empty, nullptr);
            context->CopyResource(staging.Get(), result.Get());
            D3D11_MAPPED_SUBRESOURCE mapped{};
            Check(SUCCEEDED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)), "Read bump results");
            XMFLOAT4 normals[8];
            memcpy(normals, mapped.pData, sizeof(normals));
            context->Unmap(staging.Get(), 0);
            const XMFLOAT3 expected[] = {{0, 1, 0}, {-1, 20, 0}, {0, 40, 1},
                                         {0, 1, 0}, {-2, 20, 0}, {-3, 20, 0}};
            for (unsigned i = 0; i < 6; ++i)
            {
                const auto actual = XMLoadFloat4(&normals[i]);
                const auto reference = XMVector3Normalize(XMLoadFloat3(&expected[i]));
                Check(Near(XMVectorGetX(XMVector3Length(actual)), 1.0f), "Bump normal unit length");
                Check(XMVectorGetX(XMVector3Dot(actual, reference)) > 0.99999f,
                      "Bump normal slope, axis or tiling mismatch");
            }
            Check(Near(normals[6].x, 1.0f) && Near(normals[6].y, 0.64f) && Near(normals[6].z, 0.0f) &&
                      Near(normals[6].w, 0.0f),
                  "Specular alignment, viewing angle or backface gating");
            Check(Near(normals[7].x, 0.02f) && Near(normals[7].y, 1.0f) && Near(normals[7].z, 0.050625f) &&
                      Near(normals[7].w, 0.02f),
                  "Fresnel normal/grazing/intermediate/clamped input fixtures");
            std::cout << "PASS HLSL bump normals, specular and Fresnel fixtures\n";
        }
        {
            // 실제 HLSL 함수를 실행해 UV의 단위/부호/시간 의존성을 검사한다.
            const auto scrollCode = CompileShader(directory / L"ScrollValidationCS.hlsl", "main", "cs_5_0");
            ComPtr<ID3D11ComputeShader> scrollShader;
            Check(SUCCEEDED(device->CreateComputeShader(scrollCode->GetBufferPointer(),
                                                        scrollCode->GetBufferSize(), nullptr, &scrollShader)),
                  "Scroll validation CS");
            D3D11_BUFFER_DESC cbDesc{};
            cbDesc.ByteWidth = 16;
            cbDesc.Usage = D3D11_USAGE_DEFAULT;
            cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            ComPtr<ID3D11Buffer> scrollCB;
            Check(SUCCEEDED(device->CreateBuffer(&cbDesc, nullptr, &scrollCB)), "Scroll validation CB");
            D3D11_BUFFER_DESC outDesc{};
            outDesc.ByteWidth = 8;
            outDesc.Usage = D3D11_USAGE_DEFAULT;
            outDesc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
            outDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
            outDesc.StructureByteStride = 8;
            ComPtr<ID3D11Buffer> result, staging;
            Check(SUCCEEDED(device->CreateBuffer(&outDesc, nullptr, &result)), "Scroll output");
            D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
            uavDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
            uavDesc.Buffer.NumElements = 1;
            ComPtr<ID3D11UnorderedAccessView> resultView;
            Check(SUCCEEDED(device->CreateUnorderedAccessView(result.Get(), &uavDesc, &resultView)),
                  "Scroll output view");
            outDesc.Usage = D3D11_USAGE_STAGING;
            outDesc.BindFlags = 0;
            outDesc.MiscFlags = 0;
            outDesc.StructureByteStride = 0;
            outDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            Check(SUCCEEDED(device->CreateBuffer(&outDesc, nullptr, &staging)), "Scroll staging");

            struct Fixture
            {
                XMFLOAT4 input;
                XMFLOAT2 expected;
            };

            const Fixture fixtures[] = {{{0, 0.08f, 0.02f, 4}, {1, 3}},
                                        {{2, 0.08f, 0.02f, 4}, {1.16f, 3.04f}},
                                        {{2, -0.08f, -0.02f, 4}, {0.84f, 2.96f}},
                                        {{10, 0, 0, 4}, {1, 3}}};
            for (const auto& fixture : fixtures)
            {
                context->UpdateSubresource(scrollCB.Get(), 0, nullptr, &fixture.input, 0, 0);
                auto* cb = scrollCB.Get();
                auto* uav = resultView.Get();
                context->CSSetShader(scrollShader.Get(), nullptr, 0);
                context->CSSetConstantBuffers(0, 1, &cb);
                context->CSSetUnorderedAccessViews(0, 1, &uav, nullptr);
                context->Dispatch(1, 1, 1);
                ID3D11UnorderedAccessView* empty = nullptr;
                context->CSSetUnorderedAccessViews(0, 1, &empty, nullptr);
                context->CopyResource(staging.Get(), result.Get());
                D3D11_MAPPED_SUBRESOURCE mapped{};
                Check(SUCCEEDED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)),
                      "Scroll readback");
                XMFLOAT2 uv;
                memcpy(&uv, mapped.pData, sizeof(uv));
                context->Unmap(staging.Get(), 0);
                Check(Near(uv.x, fixture.expected.x, 0.00001f) && Near(uv.y, fixture.expected.y, 0.00001f),
                      "GPU scroll UV fixture mismatch");
            }
            std::cout << "PASS actual HLSL scrolling UV at known times and directions\n";
        }
        const auto lessonVS = CompileShader(directory / L"PlaneLesson.hlsl", "VSMain", "vs_5_0");
        const auto lessonPS = CompileShader(directory / L"PlaneLesson.hlsl", "PSMain", "ps_5_0");
        ComPtr<ID3D11ShaderReflection> lessonReflection;
        Check(SUCCEEDED(D3DReflect(lessonVS->GetBufferPointer(), lessonVS->GetBufferSize(),
                                   __uuidof(ID3D11ShaderReflection), &lessonReflection)),
              "Lesson reflection");
        D3D11_SHADER_BUFFER_DESC lessonBuffer{};
        Check(SUCCEEDED(lessonReflection->GetConstantBufferByName("PlaneFrame")->GetDesc(&lessonBuffer)) &&
                  lessonBuffer.Size == 64,
              "Lesson CPU/GPU camera size");
        D3D11_SHADER_INPUT_BIND_DESC lessonBinding{};
        Check(SUCCEEDED(lessonReflection->GetResourceBindingDescByName("PlaneFrame", &lessonBinding)) &&
                  lessonBinding.BindPoint == 0,
              "Lesson b0 binding");
        std::cout << "PASS lesson VS/PS compilation and 64-byte camera layout\n";
        const auto textureVS = CompileShader(directory / L"TextureLesson.hlsl", "VSMain", "vs_5_0");
        const auto texturePS = CompileShader(directory / L"TextureLesson.hlsl", "PSTexture", "ps_5_0");
        CompileShader(directory / L"TextureLesson.hlsl", "PSUV", "ps_5_0");
        const auto scrollPS = CompileShader(directory / L"TextureLesson.hlsl", "PSScroll", "ps_5_0");
        CompileShader(directory / L"TextureLesson.hlsl", "PSScrollUV", "ps_5_0");
        CompileShader(directory / L"TextureLesson.hlsl", "PSBumpHeight", "ps_5_0");
        CompileShader(directory / L"TextureLesson.hlsl", "PSBumpNormal", "ps_5_0");
        const auto bumpPS = CompileShader(directory / L"TextureLesson.hlsl", "PSBumpLighting", "ps_5_0");
        ComPtr<ID3D11ShaderReflection> bumpReflection;
        Check(SUCCEEDED(D3DReflect(bumpPS->GetBufferPointer(), bumpPS->GetBufferSize(),
                                   __uuidof(ID3D11ShaderReflection), &bumpReflection)),
              "Moving bump reflection");
        D3D11_SHADER_BUFFER_DESC bumpBuffer{};
        auto* bumpBlock = bumpReflection->GetConstantBufferByName("TextureFrame");
        Check(SUCCEEDED(bumpBlock->GetDesc(&bumpBuffer)) && bumpBuffer.Size == sizeof(TextureLessonFrame),
              "Moving bump must use the shared 96-byte frame");
        D3D11_SHADER_VARIABLE_DESC bumpVariable{};
        Check(SUCCEEDED(bumpBlock->GetVariableByName("scrollTimeSpeedTiling")->GetDesc(&bumpVariable)) &&
                  bumpVariable.StartOffset == 64 && bumpVariable.Size == 16,
              "Moving bump must read time, speed and tiling at offset 64");
        D3D11_SHADER_INPUT_BIND_DESC bumpBinding{};
        Check(SUCCEEDED(bumpReflection->GetResourceBindingDescByName("TextureFrame", &bumpBinding)) &&
                  bumpBinding.BindPoint == 0,
              "Moving bump must read PS b0");
        std::cout << "PASS moving bump shader frame, offset and PS b0\n";
        ComPtr<ID3D11ShaderReflection> scrollReflection;
        Check(SUCCEEDED(D3DReflect(scrollPS->GetBufferPointer(), scrollPS->GetBufferSize(),
                                   __uuidof(ID3D11ShaderReflection), &scrollReflection)),
              "Scroll reflection");
        D3D11_SHADER_BUFFER_DESC scrollBuffer{};
        auto* scrollBlock = scrollReflection->GetConstantBufferByName("TextureFrame");
        Check(SUCCEEDED(scrollBlock->GetDesc(&scrollBuffer)) &&
                  scrollBuffer.Size == sizeof(TextureLessonFrame),
              "Scroll CPU/HLSL frame size");
        D3D11_SHADER_VARIABLE_DESC scrollVariable{};
        Check(SUCCEEDED(scrollBlock->GetVariableByName("scrollTimeSpeedTiling")->GetDesc(&scrollVariable)) &&
                  scrollVariable.StartOffset == 64 && scrollVariable.Size == 16,
              "Scroll field must follow the matrix");
        D3D11_SHADER_INPUT_BIND_DESC scrollBinding{};
        Check(SUCCEEDED(scrollReflection->GetResourceBindingDescByName("TextureFrame", &scrollBinding)) &&
                  scrollBinding.BindPoint == 0,
              "PS scroll b0 binding");
        std::cout << "PASS scroll shader 96-byte frame, offset 64 and PS b0\n";
        const auto specularPS =
            CompileShader(directory / L"TextureLesson.hlsl", "PSSpecularLighting", "ps_5_0");
        CompileShader(directory / L"TextureLesson.hlsl", "PSFresnelLighting", "ps_5_0");
        CompileShader(directory / L"TextureLesson.hlsl", "PSFresnelReflectance", "ps_5_0");
        ComPtr<ID3D11ShaderReflection> specularReflection;
        Check(SUCCEEDED(D3DReflect(specularPS->GetBufferPointer(), specularPS->GetBufferSize(),
                                   __uuidof(ID3D11ShaderReflection), &specularReflection)),
              "Specular reflection");
        auto* specularBlock = specularReflection->GetConstantBufferByName("TextureFrame");
        D3D11_SHADER_VARIABLE_DESC cameraVariable{};
        Check(SUCCEEDED(specularBlock->GetVariableByName("cameraPositionAndLayers")->GetDesc(&cameraVariable)) &&
                  cameraVariable.StartOffset == 80 && cameraVariable.Size == 16,
              "Specular camera must start at offset 80");
        D3D11_SHADER_BUFFER_DESC specularBuffer{};
        Check(SUCCEEDED(specularBlock->GetDesc(&specularBuffer)) &&
                  specularBuffer.Size == sizeof(TextureLessonFrame),
              "Specular CPU/HLSL frame size");
        ComPtr<ID3D11ShaderReflection> textureReflection;
        Check(SUCCEEDED(D3DReflect(texturePS->GetBufferPointer(), texturePS->GetBufferSize(),
                                   __uuidof(ID3D11ShaderReflection), &textureReflection)),
              "Texture PS reflection");
        D3D11_SHADER_INPUT_BIND_DESC textureBinding{};
        Check(SUCCEEDED(textureReflection->GetResourceBindingDescByName("heightImage", &textureBinding)) &&
                  textureBinding.BindPoint == 0 && textureBinding.Type == D3D_SIT_TEXTURE,
              "Texture must bind t0");
        Check(SUCCEEDED(textureReflection->GetResourceBindingDescByName("heightSampler", &textureBinding)) &&
                  textureBinding.BindPoint == 0 && textureBinding.Type == D3D_SIT_SAMPLER,
              "Sampler must bind s0");
        const auto actualImage =
            LoadTgaRgba(directory.parent_path().parent_path() / L"assets" / L"WaterBumps2.tga");
        Check(actualImage.width == 256 && actualImage.height == 256, "Provided image dimensions");
        unsigned minRed = 255, maxRed = 0;
        for (size_t i = 0; i < actualImage.rgba.size(); i += 4)
        {
            minRed = std::min(minRed, unsigned(actualImage.rgba[i]));
            maxRed = std::max(maxRed, unsigned(actualImage.rgba[i]));
            Check(actualImage.rgba[i + 1] == 0 && actualImage.rgba[i + 2] == 0,
                  "Provided height image must retain its original channel data");
        }
        Check(maxRed > minRed, "Height image must contain variation");
        std::cout << "PASS texture/UV shader compilation, t0/s0, original red-channel asset\n";
        const auto invalidFile = ExecutableDirectory() / L"intentional-invalid.hlsl";
        {
            std::ofstream file(invalidFile);
            file << "#error intentional compile failure\n";
        }
        bool diagnostic = false;
        try
        {
            CompileShader(invalidFile, "main", "vs_5_0");
        }
        catch (const std::exception& e)
        {
            const std::string message = e.what();
            diagnostic = message.find("intentional-invalid.hlsl") != std::string::npos &&
                         message.find("intentional compile failure") != std::string::npos;
        }
        std::filesystem::remove(invalidFile);
        Check(diagnostic, "Shader errors must identify file and compiler diagnostic");
        std::cout << "PASS readable shader compile diagnostics\n";
        auto code = CompileShader(directory / L"WaveValidationCS.hlsl", "main", "cs_5_0");
        VerifyFrameConstantsLayout(code.Get());
        auto vs = CompileShader(directory / L"OceanVS.hlsl", "main", "vs_5_0");
        auto ps = CompileShader(directory / L"OceanPS.hlsl", "main", "ps_5_0");
        VerifyFrameConstantsLayout(vs.Get());
        VerifyFrameConstantsLayout(ps.Get());
        ComPtr<ID3D11ComputeShader> shader;
        Check(SUCCEEDED(device->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr,
                                                    &shader)),
              "Create CS");
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = sizeof(FrameConstants);
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        ComPtr<ID3D11Buffer> cb;
        Check(SUCCEEDED(device->CreateBuffer(&desc, nullptr, &cb)), "Create CB");
        desc = {};
        desc.ByteWidth = 2 * 16 * 4;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
        desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        desc.StructureByteStride = 16;
        ComPtr<ID3D11Buffer> output;
        Check(SUCCEEDED(device->CreateBuffer(&desc, nullptr, &output)), "Create output");
        D3D11_UNORDERED_ACCESS_VIEW_DESC ud{};
        ud.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
        ud.Format = DXGI_FORMAT_UNKNOWN;
        ud.Buffer.NumElements = 8;
        ComPtr<ID3D11UnorderedAccessView> uav;
        Check(SUCCEEDED(device->CreateUnorderedAccessView(output.Get(), &ud, &uav)), "Create UAV");
        desc.BindFlags = 0;
        desc.MiscFlags = 0;
        desc.StructureByteStride = 0;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Buffer> staging;
        Check(SUCCEEDED(device->CreateBuffer(&desc, nullptr, &staging)), "Create staging");
        const XMFLOAT2 points[] = {{0, 0}, {3, 4}, {-11, 7}, {28, -16}};
        const float times[] = {0, 2.5f, 19.0f};
        settings = original;
        for (unsigned count : {0u, 1u, settings.waveCount})
            for (float time : times)
            {
                FrameConstants frame{};
                frame.cameraPositionAndTime.w = time;
                frame.waveControls.x = count;
                for (unsigned i = 0; i < 8; ++i)
                    frame.waves[i] = settings.waves[i];
                context->UpdateSubresource(cb.Get(), 0, nullptr, &frame, 0, 0);
                auto* cbp = cb.Get();
                auto* up = uav.Get();
                context->CSSetShader(shader.Get(), nullptr, 0);
                context->CSSetConstantBuffers(0, 1, &cbp);
                context->CSSetUnorderedAccessViews(0, 1, &up, nullptr);
                context->Dispatch(1, 1, 1);
                ID3D11UnorderedAccessView* empty = nullptr;
                context->CSSetUnorderedAccessViews(0, 1, &empty, nullptr);
                context->CopyResource(staging.Get(), output.Get());
                D3D11_MAPPED_SUBRESOURCE mapped{};
                Check(SUCCEEDED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)), "Read GPU");
                XMFLOAT4 values[8];
                memcpy(values, mapped.pData, sizeof(values));
                context->Unmap(staging.Get(), 0);
                auto positionAt = [&](XMFLOAT2 uv)
                {
                    XMVECTOR result = XMVectorSet(uv.x, 0, uv.y, 0);
                    for (unsigned i = 0; i < count; ++i)
                    {
                        const auto sample = EvaluateWaveReference(uv, time, settings.waves[i]);
                        result += XMLoadFloat3(&sample.position) - XMVectorSet(uv.x, 0, uv.y, 0);
                    }
                    return result;
                };
                for (unsigned i = 0; i < 4; ++i)
                {
                    const auto uv = points[i];
                    const float e = 0.01f;
                    const auto expected = positionAt(uv);
                    const auto tx = positionAt({uv.x + e, uv.y}) - positionAt({uv.x - e, uv.y});
                    const auto tz = positionAt({uv.x, uv.y + e}) - positionAt({uv.x, uv.y - e});
                    const auto normal = XMVector3Normalize(XMVector3Cross(tz, tx));
                    Check(XMVectorGetX(XMVector3Length(expected - XMLoadFloat4(&values[2 * i]))) < 0.002f,
                          "GPU position differs from CPU");
                    Check(XMVectorGetX(XMVector3Dot(normal, XMLoadFloat4(&values[2 * i + 1]))) > 0.9999f,
                          "GPU normal differs from finite difference");
                    Check(Near(XMVectorGetX(XMVector3Length(XMLoadFloat4(&values[2 * i + 1]))), 1),
                          "GPU normal not unit length");
                }
            }
        std::cout << "PASS HLSL reflection, shader compilation, GPU positions and finite-difference normals "
                     "(36 samples)\n";
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
