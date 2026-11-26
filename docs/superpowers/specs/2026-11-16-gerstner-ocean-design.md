# Gerstner 바다 설계와 Direct3D 11 데이터 흐름

## 목적과 합의된 방향

거친 해상전의 바다를 외형적 목표로 삼는다. 사용자는 코드를 직접 작성하기보다 구현을 읽으며 렌더링 과정을 이해한다. Gerstner 파도부터 단계적으로 확장한다. 각 리소스의 데이터 구성, 생성 옵션, Set 호출과 그 이유를 설명한다.

현재 main.cpp는 미완성이고 water.fx는 비어 있다. README의 기존 기능 설명은 현재 구현의 증거로 취급하지 않는다. 기존 buoyancy.h와 테스트는 보존하고 초기 바다 렌더러에 연결하지 않는다.

## 접근 방식

선택: Gerstner 파도 합성. 정점의 원래 좌표에서 시간에 따른 수직·수평 변위를 계산한다. 개별 파도를 격리해 관찰하기 쉽다.

대안: FFT 스펙트럼. 넓은 바다의 다양한 파장 표현에 유리하지만 학습 초기에 주파수 영역과 추가 GPU 패스가 필요하다. 초기 범위에서 제외한다.

구현 제안: Windows / VS2022 v143 / C++17 / Direct3D 11 / HLSL SM5 / x64. 외부 라이브러리와 외부 이미지 없이 시작한다. 좌표는 Y-up, 왼손 좌표계, 길이는 미터, 시간은 초로 통일한다. 구현자가 정한 값이며 사용자 지정 사양은 아니다.

## 단계별 범위

1. 창, 카메라, 평면 격자, 깊이 테스트.
2. Gerstner 한 개와 여러 개, 해석적 접선/법선, 높이·법선·와이어프레임 표시, 일시정지.
3. 절차적 하늘 반사, Fresnel, 태양 하이라이트, 작은 물결.
4. 마루의 순간 거품 마스크. 별도 상태 텍스처에 저장하는 거품 이력과 물보라는 후속 작업.
5. 장면 색상·깊이를 이용한 굴절/흡수, HDR와 톤 매핑을 별도 단계로 추가.

첫 버전은 수면 위 카메라용 유한 격자이다. 수중 카메라, 선박 반사·항적, 부력, FFT, 무한 바다 LOD, 체적 파쇄는 후속 범위다. Gerstner 파도만으로 말려 부서지는 파도나 유체 충돌을 재현할 수 있다고 설명하지 않는다.

## 파일과 책임

- main.cpp: WinMain과 App 호출.
- App.h/.cpp: 메시지 루프, 입력, 시간, 프레임 순서.
- Camera.h/.cpp: view/projection과 카메라 위치.
- graphics/D3D11Renderer.h/.cpp: device/context/swap chain, RTV/DSV, viewport, resize, present.
- graphics/Shader.h/.cpp: 파일 기준 경로 해석, D3DCompileFromFile, 오류 표시.
- ocean/OceanSettings.h: 의미와 단위가 드러나는 설정, CPU/GPU 상수 구조.
- ocean/OceanMesh.h/.cpp: 격자와 인덱스 생성.
- ocean/OceanRenderer.h/.cpp: 정점/인덱스/상수 버퍼, 셰이더와 상태의 생성 및 명시적 바인딩.
- shaders/WaveMath.hlsli: 파도 변위와 해석적 접선/법선.
- shaders/OceanVS.hlsl: 정점 변형과 clip 좌표 출력.
- shaders/WaterLighting.hlsli, OceanPS.hlsl: 픽셀별 법선 정규화와 색 계산.
- docs/ocean-rendering-guide.md: 구현 파일·함수와 대응하는 한국어 학습 설명.

초기 기본 하늘은 clear color로 시작한다. Sky/ToneMap 셰이더는 해당 단계에서만 생성한다.

## 정점·인덱스

OceanVertex = XMFLOAT3 position, 12바이트. y=0인 기준 격자다. UV와 평면 법선을 저장하지 않는다. 파도 후 법선은 셰이더에서 계산하며, 잔물결 좌표는 기준 xz에서 생성한다.

제안 기본값: 128m × 128m, 256 × 256칸, 간격 0.5m. 정점 66,049개, 인덱스 393,216개. 칸마다 삼각형 두 개다. 정점의 최대 인덱스가 65,535를 넘으므로 uint32_t와 DXGI_FORMAT_R32_UINT를 사용한다. VB 792,588바이트, IB 1,572,864바이트. 가장 짧은 기하 파장은 8m로 시작해 파장당 16구간을 확보한다. 간격보다 훨씬 작은 물결을 기하로 표현하려 하지 않는다.

정점과 인덱스는 IMMUTABLE, CPUAccessFlags=0. VB와 IB 각각의 BindFlags만 설정한다. CPU는 한 번 생성하고 GPU는 매 프레임 같은 기준 격자를 읽는다.

InputLayout: POSITION0 / R32G32B32_FLOAT / slot 0 / offset 0 / PER_VERTEX_DATA / step rate 0. stride=12, VB offset=0. HLSL 입력은 float3 position : POSITION.

## 상수 버퍼 규약

초기에는 FrameConstants b0 하나로 시작한다. 순서와 배치를 CPU/HLSL에서 일치시킨다.

| 필드 | 형식 | 바이트 offset |
|---|---|---:|
| viewProjection | XMFLOAT4X4 / row_major float4x4 | 0 |
| cameraPositionAndTime | XMFLOAT4 / float4 | 64 |
| sunDirectionAndExposure | XMFLOAT4 / float4 | 80 |
| waterColorAndRoughness | XMFLOAT4 / float4 | 96 |
| waveControls | XMUINT4 / uint4: count, displayMode, ripplesEnabled, padding | 112 |
| waves[8] | WaveGPU[8], 원소당 32바이트 | 128 |

WaveGPU는 directionAmplitudeLength(float4: dx,dz,A,L)와 steepnessPhasePadding(float4: q,phase,0,0)이다. 전체 크기 384바이트. static_assert로 크기와 주요 offset을 검사한다. CPU bool과 HLSL bool을 공유 구조에 사용하지 않는다.

행렬은 DirectXMath의 view * projection을 전치 없이 저장하고 HLSL row_major 및 mul(float4(worldPosition,1), viewProjection)을 사용한다. 좌표 변환 규약을 혼용하지 않는다.

CB는 DYNAMIC / CONSTANT_BUFFER / CPU_ACCESS_WRITE, 매 프레임 Map(WRITE_DISCARD), memcpy, Unmap. ByteWidth는 16의 배수다. 바인딩은 VSSetConstantBuffers와 PSSetConstantBuffers 각각 b0에 수행한다. 한 단계의 바인딩이 다른 단계로 전달되지 않는다.

## 파도 수식과 안정성

기준점 u=(x,z), 정규화한 방향 d, 진폭 A, 파장 L, 파수 k=2π/L, 깊은 물 근사의 각주파수 ω=sqrt(gk), θ=k dot(d,u)-ωt+phase.

P.x=x+q A d.x cosθ, P.y=A sinθ, P.z=z+q A d.y cosθ.

여러 파도의 변위를 기준점에 더한다. 매 파도를 동일한 원래 u에서 평가한다. 이전 파도의 변위 좌표를 다음 파도의 입력으로 사용하지 않는다. 단일 파도와 합성 파도 모두 같은 EvaluateWaves 경로를 사용한다. 모든 A=0이면 완전한 평면이어야 한다.

변위의 x/z 편미분을 합해 Tx=(1,0,0)+Σ∂displacement/∂x, Tz=(0,0,1)+Σ∂displacement/∂z를 만든다. 기준 좌표의 항등 성분은 한 번만 더한다. Y-up 법선은 normalize(cross(Tz,Tx))이다. PS에서 보간된 법선을 다시 정규화한다. 수평 변위가 있는 Gerstner 표면을 단순 높이장 미분으로 취급하지 않는다.

입력은 L>0, A>=0, 방향 길이>0, 모든 값 finite, count<=8. 초기에는 sum(abs(q A k))<=0.8을 보수적 제한으로 사용해 표면의 접힘을 피한다. q는 무차원이다. 거칠기를 키우려고 임의로 제한을 해제하지 않는다.

## 생성과 Set의 차이

device의 Create*는 자원/상태 객체 생성이다. context의 Set*는 이후 Draw에 사용할 대상을 선택한다. Set만으로 그림이 그려지지 않는다. 바인딩 상태는 다음 호출까지 유지되므로 각 패스가 필요한 상태를 명시적으로 지정한다. D3D11Renderer::BeginFrame은 RTV/DSV/viewport 설정과 clear를 담당하고, OceanRenderer::Draw는 IA/VS/RS/PS 및 OM depth/blend를 담당한다.

| 단계 | 설정 | 이유 |
|---|---|---|
| 출력 | OMSetRenderTargets(RTV,DSV) | 색과 깊이 기록 목적지 |
| 화면 영역 | RSSetViewports | clip 이후 NDC를 픽셀 영역으로 매핑 |
| IA | IASetInputLayout | 정점 바이트 해석 |
| IA | IASetVertexBuffers | 실제 데이터, stride, 시작 offset |
| IA | IASetIndexBuffer(R32_UINT) | 공유 정점의 연결 관계 |
| IA | IASetPrimitiveTopology(TRIANGLELIST) | 인덱스 3개당 독립 삼각형 |
| VS | VSSetShader, VSSetConstantBuffers | 형상 변형과 카메라 변환 |
| RS | RSSetState | 면 제거, solid/wireframe |
| PS | PSSetShader, PSSetConstantBuffers | 색·조명 계산 |
| OM | OMSetDepthStencilState | 수면의 앞뒤 가림 |
| OM | OMSetBlendState | 계산한 수면 색 기록 방식 |
| 실행 | DrawIndexed(indexCount,0,0) | 현재 상태와 자원을 사용해 그리기 |

초기 수면: FillMode SOLID, CullMode BACK, FrontCounterClockwise FALSE(렌더 타깃상 clockwise를 앞면으로), DepthClipEnable TRUE. 인덱스와 카메라 변환을 실제 렌더에서 확인해 위쪽 면이 앞면이 되도록 한다. 와이어프레임 상태는 별도로 생성한다.

DepthEnable TRUE, DepthWriteMask ALL, DepthFunc LESS, StencilEnable FALSE. D32_FLOAT 깊이 텍스처, clear depth=1, projection near=0.1m / far=1000m, viewport depth=[0,1]. reverse-Z를 섞지 않는다. RTV와 DSV의 크기 및 sample count는 동일하고 초기 sample count=1이다.

BlendEnable FALSE, RenderTargetWriteMask ALL, alpha=1. 첫 버전은 수면의 최종 색을 셰이더가 계산한다. 광학적 투명성과 하드웨어 alpha blend는 다른 개념이다. 후속 굴절 단계도 읽어 온 배경을 PS에서 합성하면 수면 출력의 blend를 끌 수 있다. 초기 swap-chain/RTV 형식은 R8G8B8A8_UNORM이며 PS의 최종 출력 직전에 linear→sRGB를 한 번 적용한다. 후속 HDR 단계에서는 인코딩을 최종 출력 패스로 이동한다.

초기 셰이더는 텍스처를 읽지 않으므로 SRV와 sampler는 필요 없다. 후속 단계에서는 PSSetShaderResources(tN)와 PSSetSamplers(sN)를 사용한다. 타일링 잔물결은 WRAP, 화면 색/깊이는 CLAMP를 사용한다. 동일 subresource를 RTV/DSV로 쓰면서 SRV로 읽지 않는다. 원본 장면 색·깊이와 물 합성 출력을 분리한다.

## 관찰과 설명

각 학습 단계는 숫자 키로 선택한다: 평면, 한 파도, 합성, 최종 조명. 별도 표시 모드로 와이어프레임, 높이, 법선을 제공한다. 시간 정지 시 파도와 관찰값은 고정되고 카메라는 계속 움직인다. G는 재질을 유지하면서 평면/단일/합성을 순환하고 R은 픽셀 잔물결을 끈다. 구현 검토에서 보강한 학습용 독립 제어다.

각 API 주석은 데이터 의미, 필요한 선행 조건, 생략/불일치 시 증상을 설명한다. DrawOcean 함수에서 바인딩 순서를 한눈에 볼 수 있게 하며 범용 엔진/상속 계층은 만들지 않는다.

## 검증 기준

격자 개수, 인덱스 범위, 위쪽 winding, 상수 offset/크기, 파도 무진폭/위상, 해석적 법선 대 유한차분을 검사한다. 화면에서는 평면→단일 파도→합성→조명을 같은 카메라로 비교한다. Debug/Release x64 빌드, 최소화 복원, resize, 잘못된 셰이더의 읽을 수 있는 오류를 확인한다. D3D Debug Layer가 설치된 환경에서는 error/corruption 메시지가 없어야 한다. 성능 수치와 실제 화질은 실행 확인 전 주장하지 않는다.

## 공식 참고

- https://learn.microsoft.com/en-us/windows/win32/direct3d11/d3d10-graphics-programming-guide-input-assembler-stage-getting-started
- https://learn.microsoft.com/en-us/windows/win32/api/d3d11/ns-d3d11-d3d11_buffer_desc
- https://learn.microsoft.com/en-us/windows/win32/direct3d11/d3d10-graphics-programming-guide-depth-stencil
- https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models
