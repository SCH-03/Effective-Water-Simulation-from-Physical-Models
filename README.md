# Gerstner Ocean Study

C++17 / Direct3D 11 / HLSL로 파도와 노멀, GPU 데이터 흐름을 단계적으로 이해하는 Windows 학습용 렌더러입니다. 이미지 파일은 프로젝트의 assets에 포함되어 있습니다.

## 빌드와 실행

Visual Studio 2022의 C++ 데스크톱 개발 도구와 Windows SDK가 필요합니다.

- simulator.sln을 열고 Debug 또는 Release / x64로 빌드·실행합니다.
- PowerShell: `powershell -ExecutionPolicy Bypass -File build.ps1 -Configuration Debug`
- 실행 파일: `x64/Debug/simulator.exe` 또는 `x64/Release/simulator.exe`

학습 모드는 프로젝트의 원본 HLSL을 직접 읽습니다. 0번은 PlaneLesson.hlsl, 5/6/7/8/9/F6/F7/F8은 TextureLesson.hlsl과 include한 파일입니다. HLSL 수정은 저장 후 실행하거나 프로그램 창에서 F5로 반영하며 C++ 재빌드가 필요 없습니다. 현재 x64/Debug 또는 x64/Release 실행 경로 기준의 개발용 기능입니다. 지정한 TGA는 프로젝트 assets/WaterBumps2.tga에 원본 그대로 복사되어 있습니다.

기존 바다 모드(1~4)는 빌드 때 실행 파일 옆으로 복사한 shaders 폴더를 읽습니다. 두 모드 모두 현재 작업 디렉터리에 의존하지 않습니다.

## 조작

실행 시 기본 화면은 F8입니다. Gerstner 파도 한 줄기 위에 [두 층 잔물결](docs/lessons/08-layered-ripples.md)을 얹습니다. F7에서는 같은 재질을 평면에서 볼 수 있습니다.

| 키 | 기능 |
|---|---|
| 0 | 학습 1단계 상수색 평면 |
| 5 | 학습 2단계 정지한 UV·텍스처 |
| 6 | 학습 3단계 UV 스크롤 |
| 7 | 학습 4단계 정지한 높이맵 노멀과 확산 조명 |
| 8 | 학습 5단계 움직이는 높이맵 노멀과 확산광 |
| 9 | 학습 6단계 정반사 하이라이트 |
| F6 | 학습 7단계 한 층 프레넬 반사율 |
| F7 | 학습 8단계 평면 위 두 층 잔물결 |
| F8 | 학습 9단계 Gerstner 정점 변위 + 두 층 잔물결, 기본 화면 |
| F | 범프 수면의 프레넬 반사율 표시 토글 |
| U | 5/6번 모드의 UV 색상 표시 토글 |
| 1 | 평면 격자 |
| 2 | 단일 Gerstner 파도 |
| 3 | 다섯 파도 합성 |
| 4 | 물 조명·하늘 반사·잔물결 |
| G | 재질을 유지하며 평면 → 단일 → 합성 형상 순환 |
| H / N | 7~9, F6~F8에서 잔물결 합성 높이 / 조명용 노멀 표시 토글. 기존 바다에서는 높이 / 기하 노멀 표시 토글 |
| W | 와이어프레임 토글 |
| R | 4단계의 픽셀 잔물결 토글 |
| Space | 학습 6/8/9/F6/F7/F8 또는 기존 바다의 애니메이션 정지/재개, 카메라는 계속 조작 가능 |
| 왼쪽 드래그 / 휠 | 회전 / 줌 |
| F5 | 현재 모드의 셰이더 재컴파일, 실패 시 이전 셰이더 유지 |
| Esc | 종료 |

## 코드를 읽는 순서

[학습 1단계](docs/lessons/01-plane.md)는 BuildLessonPlane → PlaneLesson::Initialize → PlaneLesson::Draw → PlaneLesson.hlsl 순서로 읽습니다. 정점 4개/인덱스 6개, 카메라 행렬, 상수색만 다룹니다. H/N/G/R은 기존 바다 모드, Space는 기존 바다와 6/8/9번 모드에서 사용합니다.

[학습 2단계](docs/lessons/02-texture-practice.md)는 TextureLessonVertex → TextureLesson의 InputLayout과 Draw → TextureLesson.hlsl 순서입니다.

[학습 3단계](docs/lessons/03-uv-scroll-practice.md)는 App의 누적 시간 → 80바이트 TextureLessonFrame → PS b0 → ScrollUV 순서입니다. 시간과 상수 버퍼를 정상적으로 전달하는 코드만 사용합니다.

[학습 4단계](docs/lessons/04-height-bump.md)는 PS의 네 이웃 높이 샘플 → HeightBumpNormal → dot(N, L) 순서입니다. 정점 위치를 움직이지 않고 표면의 방향과 밝기를 계산합니다.

[학습 5단계](docs/lessons/05-moving-bump.md)는 누적 시간 → 이동한 높이 샘플 → 노멀 → 조명 순서로 설명합니다. 이후 단계는 문제 풀이 실습 없이 계산 과정과 설정 이유를 중심으로 진행합니다.

[학습 8단계](docs/lessons/08-layered-ripples.md)는 두 회전·이동 높이 층 → 합쳐진 기울기 → 한 노멀 순서로 설명합니다.

학습 9단계(F8)의 코드 흐름은 다음과 같습니다.

1. `TextureLesson::Initialize`는 20m 폭의 기준 격자를 64×64칸으로 나눕니다. 한 변에 정점이 65개 있으므로 4,225개 정점이 파형을 따라갈 수 있습니다. 위치만 담은 정점 버퍼의 stride는 12바이트이고, 인덱스 24,576개가 삼각형 8,192개를 연결합니다. 이 버퍼는 초기화 때 한 번 만듭니다.
2. `TextureLesson::Draw`는 격자용 POSITION 입력 레이아웃과 `VSGerstner`를 선택합니다. 매 프레임 갱신한 상수 버퍼를 VS와 PS의 b0에 각각 연결하므로 큰 파도와 잔물결이 같은 초 단위 시간을 읽습니다.
3. `TextureLesson.hlsl`의 `VSGerstner`는 기준 XZ에서 파장 10m, 진폭 0.8m인 파도를 계산합니다. 변위된 위치는 삼각형의 화면 위치를 정하고, 변형 전 XZ에서 만든 UV는 잔물결이 붙을 자리를 정합니다. UV의 한 단위가 월드 20m이고 V는 −Z로 증가하므로 U 접선에는 20, V 접선에는 −20을 곱합니다.
4. 래스터라이저가 큰 파도의 두 접선을 보간하면 PS의 `ReadBumpNormal`이 각 접선의 Y 성분에 해당 방향의 잔물결 기울기를 더합니다. 두 접선을 외적하고 정규화한 노멀로 조명합니다. H는 잔물결 높이, N은 이 최종 노멀, W는 실제로 휘어진 삼각형을 보여줍니다.

코드 서식은 루트의 `.clang-format`을 기준으로 합니다. C++와 HLSL은 4칸 들여쓰기, 매개변수 사이 공백, 함수 사이 빈 줄과 중괄호 줄바꿈을 사용합니다.

[한국어 렌더링 학습 문서](docs/ocean-rendering-guide.md)에 정점·인덱스·상수 버퍼 구성, Direct3D Create/Set 설정값과 이유, 파도 미분→접선→노멀, VS→PS 흐름을 설명했습니다.

1. `simulator/App.cpp`: 한 프레임의 진행.
2. `simulator/ocean/OceanMesh.cpp`: 기준 격자와 삼각형 연결.
3. `simulator/ocean/OceanSettings.h`: CPU/GPU 상수의 약속.
4. `simulator/ocean/OceanRenderer.cpp`: 리소스 생성과 명시적 Set 호출.
5. `simulator/shaders/WaveMath.hlsli`: Gerstner 위치·접선·노멀.
6. `simulator/shaders/OceanVS.hlsl`, `OceanPS.hlsl`: 위치/노멀 전달과 표시.
7. `simulator/shaders/WaterLighting.hlsli`: Fresnel·반사·하이라이트.
8. `simulator/graphics/D3D11Renderer.cpp`: 출력 대상·깊이·viewport·resize.

파도 수치 변경은 `OceanSettings.cpp`의 MakeDefaultOceanSettings에서 시작합니다. 128m × 128m, 256 × 256칸의 불변 격자 위에서 셰이더가 파도를 계산합니다.

## 검사

- 수학·HLSL: `powershell -ExecutionPolicy Bypass -File tests/OceanMath.Tests.ps1 -Configuration Debug`
- 실행·캡처: `powershell -ExecutionPolicy Bypass -File tests/Renderer.Smoke.ps1 -Configuration Debug`
- 위 명령의 Configuration을 Release로 바꿔 최적화 빌드도 검사할 수 있습니다.

수학 검사는 학습 평면의 XZ 투영 면적과 winding, TGA 채널·원점·잘린 파일 처리, 셰이더 배치·t0/s0 연결을 확인합니다. 직접 수정한 유한한 꼭짓점 높이는 허용합니다. 파도 HLSL도 D3D11 WARP에서 실행해 36개 위치/시간/파도 구성의 위치와 노멀을 CPU 기준 및 유한차분과 비교합니다. 실행 검사는 기존 여덟 화면과 학습 평면 채움/선, 텍스처/UV 화면을 캡처하고 리사이즈·재로딩·모드 전환·D3D 경고와 오류를 확인합니다.

실행 로그는 `x64/<Configuration>/ocean-smoke.log`, PNG는 `x64/<Configuration>/captures/`에 기록합니다. 같은 이름의 이전 캡처를 덮어씁니다. Debug Layer가 없으면 실행은 계속하고 로그에 해당 제한을 기록합니다.

스크롤 검사는 실제 HLSL의 알려진 시간/방향 좌표와 80바이트 상수 배치를 확인합니다. 실행 검사는 2초 전후 PNG가 달라지고 Space 정지 전후 PNG가 같은지도 비교합니다.

## 현재 범위

큰 파도 형상·해석적 노멀·기본 물 조명을 학습하는 첫 버전입니다. 블랙플래그는 외형적 목표이며 게임 내부 기술의 복제 구현이 아닙니다. 격자는 유한하고 가장자리를 배경색으로 감춥니다. 실제 장면 반사/굴절, 거품/물보라, 선박/항적/부력, FFT, 무한 바다 LOD, 수중 렌더링은 후속 단계입니다.

기존 `buoyancy.h`, `tests/Buoyancy.Tests.ps1`, 빈 `water.fx`는 보존했지만 현재 렌더러에 연결하지 않았습니다. 현재 실행 파일은 이전 README의 --buoyancy-test/--simulation-test를 지원하지 않습니다. 위의 새 검사 명령을 사용하세요.


[학습 6단계](docs/lessons/06-specular.md)는 월드 카메라 위치 → 시선 V → 중간 방향 H → 정반사 순서입니다. TextureLesson의 상수 버퍼는 카메라 float4가 추가되어 현재 96바이트입니다.

[학습 7단계](docs/lessons/07-fresnel.md)는 Schlick 프레넬과 N·V/V·H의 구분, 엔진의 기존 환경 반사에 연결할 위치를 설명합니다. 하늘 반사는 별도로 구현하지 않으며 부력은 현재 목표에서 제외합니다.
