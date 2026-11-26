# Gerstner Ocean Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** 정점 데이터와 D3D11 상태 설정을 읽으며 이해할 수 있는 단계별 Gerstner 바다 데모를 만든다.

**Architecture:** 기준 격자는 불변 버퍼에 보관하고 VS가 파도 변위를 계산한다. 파도 수학, 물 조명, API 바인딩, 프레임 진행을 분리한다. 초기 산출물은 평면/단일 파도/합성/조명 비교와 한국어 설명이다.

**Tech Stack:** Windows, VS2022 v143, C++17, D3D11, HLSL SM5, x64.

**Spec:** ../specs/2026-11-16-gerstner-ocean-design.md

## Global Constraints

- 외부 라이브러리와 외부 이미지 없이 시작한다.
- 좌표는 Y-up, 왼손 좌표계, 길이는 미터, 시간은 초로 통일한다.
- 기존 buoyancy.h와 테스트는 보존하고 초기 바다 렌더러에 연결하지 않는다.
- API 설정의 데이터 의미, 선행 조건과 잘못 설정했을 때의 증상을 한국어로 설명한다.
- 거품 이력·물보라·굴절·HDR는 후속 단계이며 초기 완료로 주장하지 않는다.

## Review Focus

- 최소화 중 0×0: 자원 재생성과 Draw를 건너뛰고 복원 시 정상 재생성.
- 작업 디렉터리 변경: 실행 파일 기준으로 셰이더를 탐색.
- 잘못된 파도 값: 초기 검증에서 설명 가능한 오류로 차단.
- CPU/HLSL 레이아웃 불일치: size/offsetof와 shader reflection으로 탐지.
- 뒤집힌 면/법선: 평면 위쪽 렌더와 유한차분 비교로 확인.

### Task 1: 창과 D3D11 출력

**Files:** main.cpp, App.h/.cpp, Camera.h/.cpp, graphics/D3D11Renderer.h/.cpp, simulator.vcxproj 및 filters.

**Interfaces:** D3D11Renderer::Initialize(HWND), Resize(UINT width, UINT height), BeginFrame(), Present(); Device()/Context() getter. Camera::ViewProjection(float aspect) returns XMMATRIX.

- [x] App이 창 생성, 메시지 루프, resize와 최소화를 관리하도록 구성한다. 초기 main.cpp의 미완성 선언을 교체한다.
- [x] D3D11 device/context/swap chain, RTV, D32_FLOAT DSV, viewport를 만들고 blue clear를 출력한다. feature level 11_0 이상, sample count 1, HRESULT 오류 표시를 적용한다.
- [x] Debug와 Release x64 빌드 후 창 resize/최소화/복원을 확인한다. D3D debug layer 부재만으로 시작이 실패하지 않게 한다.

### Task 2: 격자 데이터와 명시적 바인딩

**Files:** ocean/OceanMesh.h/.cpp, ocean/OceanSettings.h, ocean/OceanRenderer.h/.cpp, graphics/Shader.h/.cpp, shaders/OceanVS.hlsl, shaders/OceanPS.hlsl, tests/OceanMath.Tests.cpp.

**Interfaces:** OceanVertex{XMFLOAT3 position}; OceanMeshData{vector<OceanVertex> vertices; vector<uint32_t> indices;}; BuildOceanGrid(uint32_t cells, float extentMeters) -> OceanMeshData. OceanRenderer::Initialize(ID3D11Device*, const filesystem::path& shaderDirectory), Draw(ID3D11DeviceContext*, const FrameConstants&).

- [x] 먼저 CPU 검사에 256칸→66049정점/393216인덱스, 범위 유효성, 평면 삼각형 cross(edge1,edge2).y>0, extent와 spacing 검사를 작성하고 실패를 확인한다.
- [x] 격자 생성과 IMMUTABLE VB/IB를 구현한다. stride=12, R32_UINT, POSITION float3, TRIANGLELIST를 명시한다. winding과 FrontCounterClockwise는 렌더 타깃상 투영 결과로 함께 검증한다.
- [x] VS/PS 컴파일 및 실행 파일 기준 셰이더 탐색을 구현한다. shader 폴더 재귀 복사를 프로젝트에 설정하고 빈 water.fx의 기존 복사 이벤트를 대체한다.
- [x] BeginFrame에서 RTV/DSV/viewport와 clear, OceanRenderer::Draw에서 IA/VS/RS/PS/OM depth·blend를 명시한다. 처음에는 상수색 평면과 와이어프레임으로 확인한다.
- [x] CPU 검사 통과와 다른 작업 디렉터리에서 실행을 확인한다. 셰이더 오류 시 파일명·컴파일 진단을 표시하는지 확인한다.

### Task 3: 상수와 Gerstner 변형

**Files:** ocean/OceanSettings.h, shaders/WaveMath.hlsli, shaders/OceanVS.hlsl, ocean/OceanRenderer.cpp, tests/OceanMath.Tests.cpp.

**Interfaces:** WaveGPU{XMFLOAT4 directionAmplitudeLength; XMFLOAT4 steepnessPhasePadding;}; FrameConstants는 spec의 384바이트 레이아웃. HLSL EvaluateWaves(float2 baseXZ, float timeSeconds) -> WaveSample{float3 position; float3 normal;}. 검증용 CPU EvaluateWaveReference(XMFLOAT2 baseXZ, float timeSeconds, const WaveGPU&) -> WaveReferenceSample{XMFLOAT3 position; XMFLOAT3 tangentX; XMFLOAT3 tangentZ;}.

- [x] A=0의 평면, theta=0의 수평 변위 qAd 및 높이 0, theta=π/2의 높이 A, 유한차분 접선과 법선 비교 검사를 먼저 작성한다. 크기/offsetof assert를 추가한다.
- [x] tests/OceanMath.Tests.vcxproj 콘솔 프로젝트와 tests/OceanMath.Tests.ps1을 추가한다. VS2022의 MSBuild를 vswhere로 탐색해 테스트 프로젝트를 빌드/실행하고 실패 exit code를 전파한다. 검증 명령은 powershell -File tests/OceanMath.Tests.ps1 -Configuration Debug 및 Release이다.
- [x] 규격의 Gerstner 수식과 해석적 접선을 CPU reference 및 HLSL에 구현한다. L<=0, 영벡터 방향, NaN, count>8과 steepness 한계 위반을 차단한다.
- [x] DYNAMIC CB Map(WRITE_DISCARD) 갱신, VS/PS b0 바인딩, row_major와 mul 규약을 구현한다. shader reflection으로 cbuffer 크기와 변수 offset을 검사한다.
- [x] CPU 검사를 통과시키고 평면/단일 파도/합성을 같은 카메라에서 확인한다. 높이·법선 모드 및 정지/재개를 구현하고 확인한다.

### Task 4: 물 조명과 학습 문서

**Files:** shaders/WaterLighting.hlsli, shaders/OceanPS.hlsl, App.cpp, README.md, docs/ocean-rendering-guide.md.

**Interfaces:** ShadeWater(float3 worldPosition, float3 normal, float3 cameraPosition) -> float3 linearColor. 초기 R8G8B8A8_UNORM RTV에 기록하기 직전 PS에서 linear→sRGB 변환을 한 번만 적용한다.

- [x] 정규화 법선과 시선 방향에서 Fresnel, 절차적 하늘, 태양 하이라이트를 계산한다. 먼저 잔물결을 끈 상태로 단일 파도에 비친 조명을 확인한다.
- [x] 기준 xz에서 잔물결을 추가하되 기하 변형과 픽셀 법선 디테일을 각각 끌 수 있게 한다. 화면 aliasing과 먼 거리 디테일을 확인한다.
- [x] guide에 정점 메모리, 인덱스 연결, CB 필드, Draw의 Set 호출별 선행 조건과 이유, 값 변경 실험을 실제 코드 경로와 연결해 설명한다. README의 현재 구현과 다른 기능 설명을 수정한다.
- [x] Debug/Release 빌드, CPU 검사, 단계별 화면, resize/최소화, shader 오류 진단을 확인하고 실제 검증 결과만 기록한다.

## 후속 확장

순간 마루 거품 → 이력 텍스처 → 물보라 → 장면 색/깊이 굴절 → HDR/톤 매핑 순서로 각 확장 전 세부 설계와 검증을 추가한다. 한 번에 미완성 compute/particle 자원을 넣지 않는다.

