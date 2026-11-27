#include "App.h"
#include "graphics/Shader.h"
#include <string>
#include <fstream>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR commandLine, int)
{
    const bool smoke = std::wstring(commandLine).find(L"--smoke-test") != std::wstring::npos;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    int result = 1;
    try
    {
        ThrowIfFailed(com, "Initialize COM");
        App app;
        result = app.Run(instance, smoke);
    }
    catch (const std::exception& error)
    {
        if (smoke)
        {
            std::ofstream log(ExecutableDirectory() / L"ocean-smoke.log", std::ios::app);
            log << "FAIL " << error.what() << '\n';
        }
        else
            MessageBoxA(nullptr, error.what(), "Ocean Study error", MB_OK | MB_ICONERROR);
    }
    if (SUCCEEDED(com))
        CoUninitialize();
    return result;
}
