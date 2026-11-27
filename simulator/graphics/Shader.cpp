#include "Shader.h"
#include <d3d11shader.h>
#include <Windows.h>
#include <sstream>
#include <stdexcept>

using Microsoft::WRL::ComPtr;

void ThrowIfFailed(HRESULT hr, const char* operation)
{
    if (FAILED(hr))
    {
        std::ostringstream text;
        text << operation << " failed (HRESULT 0x" << std::hex << unsigned(hr) << ")";
        throw std::runtime_error(text.str());
    }
}

std::filesystem::path ExecutableDirectory()
{
    wchar_t path[32768]{};
    const DWORD size = GetModuleFileNameW(nullptr, path, 32768);
    if (!size || size >= 32768)
        throw std::runtime_error("Cannot locate executable directory.");
    return std::filesystem::path(path).parent_path();
}

ComPtr<ID3DBlob> CompileShader(const std::filesystem::path& file, const char* entry, const char* target)
{
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
    flags |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
#endif
    ComPtr<ID3DBlob> code, errors;
    const HRESULT hr = D3DCompileFromFile(file.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, entry,
                                          target, flags, 0, &code, &errors);
    if (FAILED(hr))
    {
        std::string message = "Shader: " + file.u8string() + "\n";
        message += errors ? std::string(static_cast<const char*>(errors->GetBufferPointer()),
                                        errors->GetBufferSize())
                          : "Cannot open shader file.";
        throw std::runtime_error(message);
    }
    return code;
}

void VerifyFrameConstantsLayout(ID3DBlob* bytecode)
{
    ComPtr<ID3D11ShaderReflection> reflection;
    ThrowIfFailed(D3DReflect(bytecode->GetBufferPointer(), bytecode->GetBufferSize(),
                             __uuidof(ID3D11ShaderReflection), &reflection),
                  "D3DReflect");
    auto* cb = reflection->GetConstantBufferByName("FrameConstants");
    D3D11_SHADER_BUFFER_DESC desc{};
    ThrowIfFailed(cb->GetDesc(&desc), "Reflect FrameConstants");
    if (desc.Size != 384)
        throw std::runtime_error("FrameConstants size mismatch (expected 384 bytes).");

    struct Field
    {
        const char* name;
        UINT offset;
        UINT size;
    };

    const Field fields[] = {{"viewProjection", 0, 64},           {"cameraPositionAndTime", 64, 16},
                            {"sunDirectionAndExposure", 80, 16}, {"waterColorAndRoughness", 96, 16},
                            {"waveControls", 112, 16},           {"waves", 128, 256}};
    for (auto field : fields)
    {
        D3D11_SHADER_VARIABLE_DESC variable{};
        ThrowIfFailed(cb->GetVariableByName(field.name)->GetDesc(&variable), field.name);
        if (variable.StartOffset != field.offset || variable.Size != field.size)
            throw std::runtime_error(std::string("Constant layout mismatch: ") + field.name);
    }
}
