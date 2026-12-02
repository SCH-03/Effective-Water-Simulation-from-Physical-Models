#include "App.h"
#include "graphics/Shader.h"
#include <windowsx.h>
#include <chrono>
#include <algorithm>
#include <sstream>
#include <fstream>
#include <stdexcept>

App::~App()
{
    initialized_ = false;
    if (IsWindow(window_))
        DestroyWindow(window_);
}

LRESULT CALLBACK App::WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    App* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE)
    {
        app = static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }
    // Windows callback 경계를 C++ 예외가 넘어가지 않도록 main loop에서 다시 던진다.
    if (app)
    {
        try
        {
            return app->HandleMessage(window, message, wParam, lParam);
        }
        catch (...)
        {
            app->callbackError_ = std::current_exception();
            PostQuitMessage(1);
            return 0;
        }
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT App::HandleMessage(HWND window, UINT message, WPARAM key, LPARAM data)
{
    switch (message)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_SIZE:
        if (initialized_)
            renderer_.Resize(LOWORD(data), HIWORD(data));
        return 0;
    case WM_LBUTTONDOWN:
        dragging_ = true;
        lastMouse_ = {GET_X_LPARAM(data), GET_Y_LPARAM(data)};
        SetCapture(window);
        return 0;
    case WM_LBUTTONUP:
        dragging_ = false;
        ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        dragging_ = false;
        return 0;
    case WM_MOUSEMOVE:
        if (dragging_)
        {
            POINT current{GET_X_LPARAM(data), GET_Y_LPARAM(data)};
            camera_.Orbit(float(current.x - lastMouse_.x), float(current.y - lastMouse_.y));
            lastMouse_ = current;
        }
        return 0;
    case WM_MOUSEWHEEL:
        camera_.Zoom(float(GET_WHEEL_DELTA_WPARAM(key)) / WHEEL_DELTA);
        return 0;
    case WM_KEYDOWN:
        // 키를 누른 채 발생하는 반복 이벤트는 토글을 다시 뒤집지 않는다.
        if (data & (1LL << 30))
            return 0;
        if (key == '0')
        {
            lessonMode_ = true;
            lessonStep_ = 1;
        }
        if (key == '5')
        {
            lessonMode_ = true;
            lessonStep_ = 2;
        }
        if (key == '6')
        {
            lessonMode_ = true;
            lessonStep_ = 3;
        }
        if (key == '7')
        {
            lessonMode_ = true;
            lessonStep_ = 4;
        }
        if (key == '8')
        {
            lessonMode_ = true;
            lessonStep_ = 5;
        }
        if (key == '9')
        {
            lessonMode_ = true;
            lessonStep_ = 6;
        }
        if (key == VK_F6)
        {
            lessonMode_ = true;
            lessonStep_ = 7;
        }
        if (key == VK_F7)
        {
            lessonMode_ = true;
            lessonStep_ = 8;
        }
        if (key == VK_F8)
        {
            lessonMode_ = true;
            lessonStep_ = 9;
        }
        if (lessonMode_ && lessonStep_ >= 4 && key == 'F')
            bumpDisplay_ = bumpDisplay_ == 3 ? 0 : 3;
        if (lessonMode_ && lessonStep_ >= 4 && key == 'H')
            bumpDisplay_ = bumpDisplay_ == 1 ? 0 : 1;
        if (lessonMode_ && lessonStep_ >= 4 && key == 'N')
            bumpDisplay_ = bumpDisplay_ == 2 ? 0 : 2;
        if (lessonMode_ && (lessonStep_ == 2 || lessonStep_ == 3) && key == 'U')
            showUV_ = !showUV_;
        if (key >= '1' && key <= '4')
        {
            lessonMode_ = false;
            stage_ = unsigned(key - '1');
            geometryMode_ = std::min(stage_, 2u);
            displayMode_ = 0;
        }
        // 형상과 재질을 따로 비교: 4단계에서도 평면/단일/합성 파도를 선택 가능.
        if (!lessonMode_ && key == 'G')
            geometryMode_ = (geometryMode_ + 1) % 3;
        if (!lessonMode_ && key == 'H')
            displayMode_ = displayMode_ == 1 ? 0 : 1;
        if (!lessonMode_ && key == 'N')
            displayMode_ = displayMode_ == 2 ? 0 : 2;
        if (key == 'W')
            wireframe_ = !wireframe_;
        if (!lessonMode_ && key == 'R')
            ripples_ = !ripples_;
        if ((!lessonMode_ || lessonStep_ == 3 || lessonStep_ >= 5) && key == VK_SPACE)
            paused_ = !paused_;
        if (key == VK_ESCAPE)
            DestroyWindow(window);
        if (key == VK_F5 && initialized_)
        {
            try
            {
                if (lessonMode_)
                {
                    // 개발용: x64/Debug 또는 x64/Release에서 두 단계 위의 원본을 읽는다.
                    auto shaderDirectory =
                        ExecutableDirectory().parent_path().parent_path() / L"simulator" / L"shaders";
                    if (lessonStep_ == 1)
                        planeLesson_.ReloadShaders(renderer_.Device(), shaderDirectory);
                    else
                        textureLesson_.ReloadShaders(renderer_.Device(), shaderDirectory);
                }
                else
                    ocean_.ReloadShaders(renderer_.Device(), ExecutableDirectory() / L"shaders");
            }
            catch (const std::exception& e)
            {
                MessageBoxA(window, e.what(), "Shader reload failed (previous shader kept)",
                            MB_OK | MB_ICONERROR);
            }
        }
        UpdateTitle();
        return 0;
    }
    return DefWindowProcW(window, message, key, data);
}

void App::UpdateTitle()
{
    if (lessonMode_)
    {
        std::wstring title;
        if (lessonStep_ == 1)
            title = L"Lesson 1 | 0: Plane  5: Texture  6: Scroll  W: Wire  F5: Reload";
        else if (lessonStep_ == 2)
            title = L"Lesson 2 | 5: Static texture  6: Scroll  U: UV debug  W: Wire  F5: Reload";
        else if (lessonStep_ == 3)
            title = L"Lesson 3 | 6: UV Scroll  5: Static  U: Sample UV  Space: Pause  F5: Reload";
        else
        {
            title =
                lessonStep_ == 4
                    ? L"Lesson 4 | 7: Static bump  8: Moving bump  H: Height  N: Normal  F5: Reload"
                    : L"Lesson 5 | 8: Moving bump  7: Static  Space: Pause  H: Height  N: Normal  F5: Reload";
            if (lessonStep_ == 6)
                title = L"Lesson 6 | 9: Specular  8: Diffuse  Space: Pause  H: Height  N: Normal  F5: Reload";
            if (lessonStep_ == 7)
                title = L"Lesson 7 | F6: Fresnel  9: Specular  F: Reflectance  Space: Pause  F5: Reload";
            if (lessonStep_ == 8)
                title = L"Lesson 8 | F7: Layered ripples  F6: Single layer  F: Reflectance  Space: Pause  "
                        L"F5: Reload";
            if (lessonStep_ == 9)
                title = L"Lesson 9 | F8: Gerstner + ripples  F7: Flat  W: Wire  N: Normal  Space: Pause";
            if (bumpDisplay_ == 1)
                title += L" | HEIGHT";
            else if (bumpDisplay_ == 2)
                title += L" | NORMAL";
            else if (bumpDisplay_ == 3)
                title += L" | FRESNEL REFLECTANCE";
            else
                title += L" | LIGHTING";
        }
        if ((lessonStep_ == 2 || lessonStep_ == 3) && showUV_)
            title += L" | UV DEBUG";
        if ((lessonStep_ == 3 || lessonStep_ >= 5) && paused_)
            title += L" | PAUSED";
        if (wireframe_)
            title += L" | WIRE";
        SetWindowTextW(window_, title.c_str());
        return;
    }
    const wchar_t* stages[] = {L"1: Flat grid", L"2: Single Gerstner", L"3: Wave sum", L"4: Water lighting"};
    std::wostringstream title;
    const wchar_t* geometry[] = {L"Flat", L"Single", L"Sum"};
    title << L"Ocean Study | " << stages[stage_] << L" | G: " << geometry[geometryMode_]
          << L" | H: Height  N: Normal  W: Wire  R: Ripples  Space: Pause  F5: Reload";
    if (displayMode_)
        title << (displayMode_ == 1 ? L" | HEIGHT" : L" | NORMAL");
    if (wireframe_)
        title << L" | WIRE";
    if (paused_)
        title << L" | PAUSED";
    SetWindowTextW(window_, title.str().c_str());
}

void App::DrawFrame(float dt)
{
    if (callbackError_)
        std::rethrow_exception(callbackError_);

    if (!renderer_.BeginFrame())
        return;

    if (lessonMode_)
    {
        DirectX::XMFLOAT4X4 viewProjection;
        DirectX::XMStoreFloat4x4(&viewProjection, camera_.ViewProjection(renderer_.AspectRatio()));
        if (lessonStep_ == 1)
            planeLesson_.Draw(renderer_.Context(), viewProjection, wireframe_);
        else
        {
            bool scrolling = lessonStep_ == 3 || lessonStep_ >= 5;
            bool bumpMapping = lessonStep_ >= 4;
            if (scrolling && !paused_)
                scrollTime_ += dt; // 이전 프레임 이후 경과한 초를 누적
            LessonLighting lighting = LessonLighting::Diffuse;
            if (lessonStep_ == 6)
                lighting = LessonLighting::Specular;
            else if (lessonStep_ >= 7)
                lighting = LessonLighting::Fresnel;

            LessonSurface surface = LessonSurface::SingleLayer;
            if (lessonStep_ == 8)
                surface = LessonSurface::LayeredPlane;
            else if (lessonStep_ == 9)
                surface = LessonSurface::Gerstner;

            textureLesson_.Draw(renderer_.Context(), viewProjection, camera_.Position(), wireframe_, showUV_,
                                scrolling, scrollTime_, bumpMapping, bumpDisplay_, lighting,
                                surface);
        }
        return;
    }

    if (!paused_)
        time_ += dt;

    FrameConstants frame{};
    DirectX::XMStoreFloat4x4(&frame.viewProjection, camera_.ViewProjection(renderer_.AspectRatio()));
    const auto camera = camera_.Position();
    frame.cameraPositionAndTime = {camera.x, camera.y, camera.z, time_};
    frame.sunDirectionAndExposure = {-0.45f, 0.72f, 0.38f, settings_.exposure};
    frame.waterColorAndRoughness = {settings_.waterColor.x, settings_.waterColor.y, settings_.waterColor.z,
                                    settings_.roughness};
    frame.waveControls = {geometryMode_ == 0   ? 0
                          : geometryMode_ == 1 ? 1
                                               : settings_.waveCount,
                          displayMode_  ? displayMode_
                          : stage_ == 3 ? 3u
                                        : 0u,
                          stage_ == 3 && ripples_ ? 1u : 0u, 0};
    frame.waves = settings_.waves;
    ocean_.Draw(renderer_.Context(), frame, wireframe_);
}

int App::Run(HINSTANCE instance, bool smokeTest)
{
    WNDCLASSW type{};
    type.lpfnWndProc = WindowProcedure;
    type.hInstance = instance;
    type.lpszClassName = L"GerstnerOceanStudy";
    type.hCursor = LoadCursor(nullptr, IDC_ARROW);
    if (!RegisterClassW(&type))
        throw std::runtime_error("Cannot register ocean window.");
    RECT rect{0, 0, 1280, 720};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    window_ = CreateWindowExW(0, type.lpszClassName, L"Ocean Study", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                              CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr,
                              instance, this);
    if (!window_)
        throw std::runtime_error("Cannot create ocean window.");
    ValidateOceanSettings(settings_);
    renderer_.Initialize(window_);
    ocean_.Initialize(renderer_.Device(), ExecutableDirectory() / L"shaders");
    auto shaderDirectory = ExecutableDirectory().parent_path().parent_path() / L"simulator" / L"shaders";
    planeLesson_.Initialize(renderer_.Device(), shaderDirectory);
    auto imagePath = ExecutableDirectory().parent_path().parent_path() / L"assets" / L"WaterBumps2.tga";
    textureLesson_.Initialize(renderer_.Device(), renderer_.Context(), shaderDirectory, imagePath);
    initialized_ = true;
    UpdateTitle();
    if (!smokeTest)
        ShowWindow(window_, SW_SHOW);
    std::ofstream log;
    if (smokeTest)
    {
        lessonMode_ = false; // 기존 여덟 파도 화면도 이전과 같은 경로로 회귀 검사한다.
        log.open(ExecutableDirectory() / L"ocean-smoke.log");
        log << "Device: " << (renderer_.IsWarp() ? "WARP" : "hardware")
            << ", debug layer: " << (renderer_.DebugLayerEnabled() ? "enabled" : "unavailable") << '\n';
        SendMessageW(window_, WM_SIZE, SIZE_MINIMIZED, 0);
        if (renderer_.BeginFrame())
            throw std::runtime_error("Minimized renderer attempted a frame.");
        SendMessageW(window_, WM_SIZE, SIZE_RESTORED, MAKELPARAM(800, 450));
        DrawFrame(0);
        renderer_.CheckDebugMessages();
        SendMessageW(window_, WM_SIZE, SIZE_RESTORED, MAKELPARAM(1280, 720));
        log << "PASS zero-size, resize and restore\n";
        ocean_.ReloadShaders(renderer_.Device(), ExecutableDirectory() / L"shaders");
        log << "PASS shader reload\n";
        bool rejected = false;
        try
        {
            ocean_.ReloadShaders(renderer_.Device(), ExecutableDirectory() / L"nonexistent-smoke-shaders");
        }
        catch (const std::exception&)
        {
            rejected = true;
        }
        if (!rejected)
            throw std::runtime_error("Missing shader directory was accepted.");
        DrawFrame(0);
        renderer_.CheckDebugMessages();
        log << "PASS failed shader reload preserves previous renderer\n";
    }
    auto previous = std::chrono::steady_clock::now();
    MSG message{};
    unsigned frameIndex = 0;
    const wchar_t* captures[] = {L"01-flat.png",           L"02-single-wave.png", L"03-wave-sum.png",
                                 L"04-water-lighting.png", L"05-normals.png",     L"06-wireframe.png",
                                 L"07-single-water.png",   L"08-flat-water.png"};
    while (message.message != WM_QUIT)
    {
        if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
            continue;
        }
        const auto now = std::chrono::steady_clock::now();
        const float dt = std::clamp(std::chrono::duration<float>(now - previous).count(), 0.0f, 0.05f);
        previous = now;
        if (smokeTest)
        {
            unsigned view = frameIndex / 15;
            stage_ = std::min(view, 3u);
            geometryMode_ = std::min(view, 2u);
            displayMode_ = view == 4 ? 2 : 0;
            wireframe_ = view == 5;
            if (view == 6 || view == 7)
            {
                // 사용자 G 입력 경로로 재질을 유지한 채 형상만 바꾸는 것도 검사한다.
                SendMessageW(window_, WM_KEYDOWN, 'G', 0);
                if (view == 6)
                    SendMessageW(window_, WM_KEYDOWN, 'G', 0);
                const unsigned expected = view == 6 ? 1 : 0;
                if (geometryMode_ != expected || stage_ != 3)
                    throw std::runtime_error("Independent geometry control failed.");
            }
        }
        DrawFrame(smokeTest ? 1.0f / 60.0f : dt);
        if (smokeTest && frameIndex % 15 == 14)
        {
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / captures[frameIndex / 15]);
            renderer_.CheckDebugMessages();
            log << "PASS capture " << frameIndex / 15 + 1 << " (visible ocean), no D3D warnings/errors\n";
        }
        renderer_.Present(!smokeTest);
        if (smokeTest && ++frameIndex == 120)
        {
            const float before = time_;
            paused_ = true;
            camera_.Orbit(10, 0);
            DrawFrame(1);
            if (time_ != before)
                throw std::runtime_error("Pause did not freeze wave time.");
            renderer_.CheckDebugMessages();
            log << "PASS paused wave time with movable camera\n";

            // 사용자와 같은 키 경로로 학습 평면에 진입한다.
            SendMessageW(window_, WM_KEYDOWN, '0', 0);
            if (!lessonMode_)
                throw std::runtime_error("Lesson key did not select plane.");
            wireframe_ = false;
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"09-lesson-plane.png");
            SendMessageW(window_, WM_KEYDOWN, VK_F5, 0);
            // 실제 오류 진단은 CPU 검사에서, 재로딩 후 유지 여부는 화면으로 검사.
            bool lessonReloadRejected = false;
            try
            {
                planeLesson_.ReloadShaders(renderer_.Device(),
                                           ExecutableDirectory() / L"nonexistent-smoke-shaders");
            }
            catch (const std::exception&)
            {
                lessonReloadRejected = true;
            }
            if (!lessonReloadRejected)
                throw std::runtime_error("Lesson accepted missing shader directory.");
            SendMessageW(window_, WM_KEYDOWN, 'W', 0);
            DrawFrame(0);
            // 삼각형 두 개의 선만 그리므로 전체 화면의 0.01% 이상이면 가시성 통과.
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"10-lesson-wire.png", 0.0001f);
            renderer_.CheckDebugMessages();
            SendMessageW(window_, WM_KEYDOWN, '4', 0);
            if (lessonMode_)
                throw std::runtime_error("Ocean key did not leave lesson.");
            wireframe_ = false;
            DrawFrame(0);
            renderer_.CheckDebugMessages();
            log << "PASS lesson plane, wireframe, reload/failure preservation, ocean return\n";
            SendMessageW(window_, WM_KEYDOWN, '5', 0);
            if (!lessonMode_ || lessonStep_ != 2)
                throw std::runtime_error("Texture lesson key failed.");
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"11-texture-lesson.png");
            SendMessageW(window_, WM_KEYDOWN, 'U', 0);
            if (!showUV_)
                throw std::runtime_error("UV debug key failed.");
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"12-texture-uv.png");
            SendMessageW(window_, WM_KEYDOWN, VK_F5, 0);
            bool textureReloadRejected = false;
            try
            {
                textureLesson_.ReloadShaders(renderer_.Device(),
                                             ExecutableDirectory() / L"nonexistent-smoke-shaders");
            }
            catch (const std::exception&)
            {
                textureReloadRejected = true;
            }
            if (!textureReloadRejected)
                throw std::runtime_error("Texture lesson accepted missing shader directory.");
            SendMessageW(window_, WM_KEYDOWN, 'U', 0);
            DrawFrame(0);
            renderer_.CheckDebugMessages();
            log << "PASS texture, UV debug, source reload/failure preservation\n";
            SendMessageW(window_, WM_KEYDOWN, '6', 0);
            if (lessonStep_ != 3)
                throw std::runtime_error("Scroll lesson key failed.");
            scrollTime_ = 0;
            if (paused_)
                SendMessageW(window_, WM_KEYDOWN, VK_SPACE, 0);
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"13-scroll-start.png");
            DrawFrame(2);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"14-scroll-after.png");
            SendMessageW(window_, WM_KEYDOWN, VK_SPACE, 0);
            const float scrollBefore = scrollTime_;
            DrawFrame(1);
            if (scrollTime_ != scrollBefore)
                throw std::runtime_error("Scroll pause did not freeze time.");
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"15-scroll-paused.png");
            SendMessageW(window_, WM_KEYDOWN, 'U', 0);
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"16-scroll-uv.png");
            SendMessageW(window_, WM_KEYDOWN, VK_F5, 0);
            DrawFrame(0);
            renderer_.CheckDebugMessages();
            log << "PASS scrolling clock, pause, sample UV and source reload\n";
            SendMessageW(window_, WM_KEYDOWN, '7', 0);
            if (!lessonMode_ || lessonStep_ != 4)
                throw std::runtime_error("Bump lesson key failed.");
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"17-bump-lighting.png");
            SendMessageW(window_, WM_KEYDOWN, 'H', 0);
            if (bumpDisplay_ != 1)
                throw std::runtime_error("Bump height key failed.");
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"18-bump-height.png");
            SendMessageW(window_, WM_KEYDOWN, 'N', 0);
            if (bumpDisplay_ != 2)
                throw std::runtime_error("Bump normal key failed.");
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"19-bump-normal.png");
            SendMessageW(window_, WM_KEYDOWN, VK_F5, 0);
            DrawFrame(0);
            renderer_.CheckDebugMessages();
            SendMessageW(window_, WM_KEYDOWN, 'N', 0);
            if (bumpDisplay_ != 0)
                throw std::runtime_error("Bump lighting return failed.");
            DrawFrame(2);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"20-bump-static.png");
            log << "PASS bump lighting, height, normal and source reload\n";
            SendMessageW(window_, WM_KEYDOWN, '8', 0);
            if (!lessonMode_ || lessonStep_ != 5)
                throw std::runtime_error("Moving bump key failed.");
            scrollTime_ = 0;
            if (paused_)
                SendMessageW(window_, WM_KEYDOWN, VK_SPACE, 0);
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"21-moving-bump-start.png");
            DrawFrame(2);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"22-moving-bump-after.png");
            SendMessageW(window_, WM_KEYDOWN, VK_SPACE, 0);
            const float bumpBeforePause = scrollTime_;
            DrawFrame(1);
            if (scrollTime_ != bumpBeforePause)
                throw std::runtime_error("Moving bump pause failed.");
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"23-moving-bump-paused.png");
            SendMessageW(window_, WM_KEYDOWN, VK_SPACE, 0);
            DrawFrame(1);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"24-moving-bump-resumed.png");
            SendMessageW(window_, WM_KEYDOWN, 'H', 0);
            if (bumpDisplay_ != 1)
                throw std::runtime_error("Moving bump height key failed.");
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"25-moving-bump-height.png");
            SendMessageW(window_, WM_KEYDOWN, 'N', 0);
            if (bumpDisplay_ != 2)
                throw std::runtime_error("Moving bump normal key failed.");
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"26-moving-bump-normal.png");
            SendMessageW(window_, WM_KEYDOWN, VK_F5, 0);
            DrawFrame(0);
            renderer_.CheckDebugMessages();
            SendMessageW(window_, WM_KEYDOWN, 'N', 0);
            SendMessageW(window_, WM_KEYDOWN, '7', 0);
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"27-static-bump-return.png");
            log << "PASS moving bump time, pause/resume, displays, reload and static return\n";
            SendMessageW(window_, WM_KEYDOWN, '9', 0);
            if (!lessonMode_ || lessonStep_ != 6)
                throw std::runtime_error("Specular lesson key failed.");
            scrollTime_ = 0;
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"28-specular-start.png");
            DrawFrame(2);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"29-specular-after.png");
            SendMessageW(window_, WM_KEYDOWN, VK_SPACE, 0);
            const float specularTime = scrollTime_;
            DrawFrame(1);
            if (scrollTime_ != specularTime)
                throw std::runtime_error("Specular time did not pause.");
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"30-specular-paused.png");
            camera_.Orbit(80, 0);
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"31-specular-orbit.png");
            camera_.Orbit(-80, 0);
            SendMessageW(window_, WM_KEYDOWN, VK_F5, 0);
            DrawFrame(0);
            renderer_.CheckDebugMessages();
            log << "PASS specular lesson, animation, pause, camera and reload\n";
            SendMessageW(window_, WM_KEYDOWN, VK_F6, 0);
            if (!lessonMode_ || lessonStep_ != 7)
                throw std::runtime_error("Fresnel lesson key failed.");
            scrollTime_ = 0;
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"32-fresnel-lighting.png");
            SendMessageW(window_, WM_KEYDOWN, 'F', 0);
            if (bumpDisplay_ != 3)
                throw std::runtime_error("Fresnel reflectance key failed.");
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"33-fresnel-reflectance.png");
            SendMessageW(window_, WM_KEYDOWN, 'F', 0);
            DrawFrame(1);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"34-fresnel-paused.png");
            SendMessageW(window_, WM_KEYDOWN, VK_SPACE, 0);
            DrawFrame(2);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"35-fresnel-moving.png");
            SendMessageW(window_, WM_KEYDOWN, VK_F5, 0);
            DrawFrame(0);
            renderer_.CheckDebugMessages();
            log << "PASS Fresnel lesson, reflectance display, pause and motion\n";
            SendMessageW(window_, WM_KEYDOWN, VK_F7, 0);
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"36-layered-flat.png");
            SendMessageW(window_, WM_KEYDOWN, VK_F8, 0);
            DrawFrame(0);
            renderer_.SaveCapture(ExecutableDirectory() / L"captures" / L"37-gerstner-bump.png");
            renderer_.CheckDebugMessages();
            log << "PASS layered plane and Gerstner lesson\nPASS renderer smoke\n";
            DestroyWindow(window_);
        }
        if (IsIconic(window_))
            Sleep(16);
    }
    if (callbackError_)
        std::rethrow_exception(callbackError_);
    initialized_ = false;
    return int(message.wParam);
}
