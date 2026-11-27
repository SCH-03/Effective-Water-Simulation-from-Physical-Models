#pragma once
#include <d3dcompiler.h>
#include <filesystem>
#include <wrl/client.h>

Microsoft::WRL::ComPtr<ID3DBlob> CompileShader(const std::filesystem::path& file, const char* entry,
                                               const char* target);
void VerifyFrameConstantsLayout(ID3DBlob* bytecode);
void ThrowIfFailed(HRESULT hr, const char* operation);
std::filesystem::path ExecutableDirectory();
