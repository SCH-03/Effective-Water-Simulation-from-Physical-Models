#pragma once
#include "Camera.h"
#include "graphics/D3D11Renderer.h"
#include "ocean/OceanRenderer.h"
#include "lessons/PlaneLesson.h"
#include "lessons/TextureLesson.h"
#include <Windows.h>
#include <exception>

class App
{
  public:
    ~App();
    int Run(HINSTANCE instance, bool smokeTest);

  private:
    static LRESULT CALLBACK WindowProcedure(HWND, UINT, WPARAM, LPARAM);
    LRESULT HandleMessage(HWND, UINT, WPARAM, LPARAM);
    void DrawFrame(float deltaSeconds);
    void UpdateTitle();
    HWND window_ = nullptr;
    D3D11Renderer renderer_;
    OceanRenderer ocean_;
    PlaneLesson planeLesson_;
    TextureLesson textureLesson_;
    OceanSettings settings_ = MakeDefaultOceanSettings();
    Camera camera_;
    float time_ = 0;
    unsigned stage_ = 3, displayMode_ = 0, geometryMode_ = 2;
    bool initialized_ = false, paused_ = false, wireframe_ = false, ripples_ = true, dragging_ = false;
    bool lessonMode_ = true;
    unsigned lessonStep_ = 8;
    unsigned bumpDisplay_ = 0; // 0: 조명, 1: 높이, 2: 노멀, 3: 프레넬 반사율
    float scrollTime_ = 0;
    bool showUV_ = false;
    POINT lastMouse_{};
    std::exception_ptr callbackError_;
};
