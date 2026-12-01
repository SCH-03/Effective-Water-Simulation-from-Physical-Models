# Gerstner 바다를 코드로 읽는 순서

이 문서는 `simulator/` 안의 실제 C++/HLSL 구현을 설명합니다. 모든 좌표는 Y-up 왼손 좌표계, 길이는 미터, 시간은 초입니다. 이 버전은 유한한 격자 위에 파도를 합성하는 학습용 렌더러입니다.

기본 화면은 F6 [학습 7단계 프레넬](lessons/07-fresnel.md)입니다. 이전 정반사는 9번입니다. 확산광만 있는 잔물결은 8번입니다. 정지한 범프 조명은 7번입니다. [학습 3단계 UV 스크롤](lessons/03-uv-scroll-practice.md)은 6번, [학습 2단계](lessons/02-texture-practice.md)는 5번, [학습 1단계](lessons/01-plane.md)는 0번에서 볼 수 있습니다. 아래 설명은 1~4 키로 선택하는 기존 바다 모드 기준입니다.

## 1. 먼저 화면에서 확인하기

`simulator.sln`을 Debug 또는 Release / x64로 실행합니다.

| 입력 | 확인할 내용 |
|---|---|
| 0 | 별도의 정점 4개 학습 평면으로 전환 |
| 1 | 변형 없는 평면 격자 |
| 2 | Gerstner 파도 하나 |
| 3 | 서로 다른 방향·파장의 파도 다섯 개 |
| 4 | 합성 파도 + 물 반사·태양 하이라이트·잔물결 |
| G | 재질은 유지하며 평면 → 단일 → 합성 형상 순환 |
| H | 높이를 색으로 보기/원래 표시로 복귀 |
| N | 기하 노멀을 RGB로 보기/원래 표시로 복귀 |
| W | 와이어프레임 켜기/끄기 |
| R | 4단계의 픽셀 잔물결 켜기/끄기 |
| Space | 파도 시간 정지/재개 |
| 마우스 왼쪽 드래그 / 휠 | 원점 주위 회전 / 거리 조절 |
| F5 | 실행 파일 옆 shaders를 재컴파일. 실패 시 이전 셰이더 유지 |

추천 실험: `2 → Space → W`로 정점이 마루에 모이는 모양을 관찰하세요. W를 끄고 N을 누르면 같은 형상의 표면 방향을 볼 수 있습니다. 정지 중에도 카메라는 움직입니다. 4단계에서 R을 끄면 큰 형상과 잔물결의 차이가 보입니다. G를 눌러 같은 물 재질을 평면/단일/합성 파도에서 비교할 수 있습니다. N 모드는 비교를 위해 잔물결을 제외한 기하 노멀을 표시합니다.

## 2. 한 프레임의 호출 순서

`main.cpp → App::Run → App::DrawFrame` 순서로 읽습니다.

1. Windows 메시지를 처리해 카메라·표시 모드 등을 갱신합니다.
2. `D3D11Renderer::BeginFrame`이 색상/깊이 출력과 viewport를 연결하고 지웁니다.
3. `App::DrawFrame`이 시간·행렬·파도 설정을 `FrameConstants`에 모읍니다.
4. `OceanRenderer::Draw`가 상수를 업로드하고 IA/VS/RS/PS/OM 상태를 설정합니다.
5. `DrawIndexed`가 정점 처리와 삼각형 렌더링을 실행합니다.
6. `Present`가 그린 화면을 표시합니다.

`device->Create*`는 GPU 자원/상태를 생성합니다. `context->*Set*`는 다음 Draw에 사용할 것을 고릅니다. Set만으로 그림이 그려지지는 않습니다. 상태는 유지되므로 바다 패스가 필요한 상태를 명시적으로 설정합니다.

## 3. 기준 격자: OceanMesh.h/.cpp

정점 하나는 `XMFLOAT3 position`뿐이며 12바이트입니다. 노멀과 UV는 저장하지 않습니다. 기준 평면의 y는 모두 0입니다. 파도가 움직여도 이 버퍼 자체의 값은 바뀌지 않습니다.

128m 폭을 256칸으로 나누므로 간격은 0.5m, 한 줄에 정점 257개입니다.

- 정점: 257 × 257 = 66,049개, 792,588바이트.
- 삼각형: 256 × 256 × 2 = 131,072개.
- 인덱스: 삼각형마다 3개, 총 393,216개, 1,572,864바이트.

인덱스는 중복 정점을 만들지 않고 삼각형의 연결 관계를 저장합니다. 최대 정점 번호 66,048은 uint16 범위를 넘으므로 uint32/R32_UINT가 필요합니다.

칸의 네 점을 a=왼쪽 위, b=오른쪽 위, c=왼쪽 아래, d=오른쪽 아래로 놓고 `{a,c,b}`, `{b,c,d}`로 연결합니다. 여기서 위/아래는 격자 배열의 행이며 Z가 증가하는 순서입니다. 이 순서로 만든 삼각형의 월드 공간 외적은 +Y입니다. 카메라 변환 이후 렌더 타깃상의 clockwise가 앞면이 되도록 RS 상태를 맞췄습니다.

격자 해상도는 표현 가능한 파장의 한계와 관계가 있습니다. 최단 기하 파장 8m에 16구간을 배치합니다. 이보다 훨씬 작은 물결은 정점으로 표현하지 않고 PS 노멀 디테일로 표현합니다.

## 4. 버퍼 생성: OceanRenderer::Initialize

| 리소스 | Usage / BindFlags / CPUAccessFlags | 왜 이렇게 쓰나 |
|---|---|---|
| VB | IMMUTABLE / VERTEX_BUFFER / 0 | 기준 정점은 생성 후 수정하지 않음 |
| IB | IMMUTABLE / INDEX_BUFFER / 0 | 삼각형 연결은 변하지 않음 |
| CB | DYNAMIC / CONSTANT_BUFFER / WRITE | 시간과 카메라를 매 프레임 CPU에서 기록 |

IMMUTABLE 버퍼는 생성할 때 초기 데이터를 전달해야 합니다. 생성 후 CPU 벡터는 해제해도 GPU 버퍼는 남습니다.

CB는 `Map(WRITE_DISCARD) → memcpy → Unmap`으로 갱신합니다. 이전 내용은 필요 없고 이번 프레임의 값 전체를 새로 씁니다. GPU가 이전 프레임 값을 읽고 있을 수도 있으므로 일반 CPU 메모리 포인터처럼 다루지 않습니다. Map으로 받은 포인터는 Unmap 이후 보관/사용하지 않습니다.

## 5. CPU와 HLSL의 약속: OceanSettings.h / Frame.hlsli

`FrameConstants`는 384바이트이며 다음 배치를 공유합니다.

| offset | 필드 | 의미 |
|---:|---|---|
| 0 | viewProjection, 64바이트 | 월드 위치를 clip 공간으로 변환 |
| 64 | cameraPositionAndTime | xyz 카메라 위치, w 시간 |
| 80 | sunDirectionAndExposure | xyz 표면→태양 방향, w 노출 배율 |
| 96 | waterColorAndRoughness | rgb 선형 물색, w 거칠기 |
| 112 | waveControls | x 파도 수, y 표시 모드, z 잔물결 여부, w 미사용 |
| 128 | waves[8], 원소당 32바이트 | 방향/진폭/파장, 수평 변위 강도/위상 |

CB 크기는 16의 배수여야 합니다. C++ float3나 bool을 무심코 추가하면 HLSL packing과 달라질 수 있어 float4/uint4 단위로 묶었습니다. `static_assert`는 C++ 배치를, `VerifyFrameConstantsLayout`의 shader reflection은 컴파일된 HLSL 배치를 검사합니다.

행렬 규약은 CPU의 `view * projection`, HLSL의 `row_major`와 `mul(float4(position,1), viewProjection)`입니다. CPU에서 전치하지 않습니다. 행렬 저장 형식과 곱셈 방향을 서로 혼용하면 위치가 엉뚱하게 투영됩니다.

표시 모드 값은 0=단순 조명, 1=높이, 2=기하 노멀, 3=물 조명입니다. App이 1~4 학습 단계와 H/N 키를 이 값에 연결합니다.

## 6. Gerstner 위치: WaveMath.hlsli

먼저 파도 하나만 봅니다. d는 정규화된 XZ 방향, A는 진폭, L은 파장, q는 수평 변위 강도입니다.

```
k = 2π / L
ω = sqrt(9.81 × k)
θ = k × dot(d, baseXZ) − ω × time + initialPhase

변위 = (q A dx cosθ, A sinθ, q A dz cosθ)
```

`A sinθ`가 위아래 움직임이고 cos항이 수평 움직임입니다. 수평 이동으로 정점들이 마루 쪽에 모여 뾰족한 형상이 됩니다. ω는 깊은 물 파도의 분산 관계 근사입니다. 완전한 유체 시뮬레이션은 아닙니다.

여러 파도는 같은 기준점에서 계산한 변위를 더합니다. 이전 파도로 옮긴 좌표를 다음 파도에 다시 넣지 않습니다.

`sum(q A k) <= 0.8`을 검사해 지나친 수평 압축과 표면 접힘을 피합니다. q만 계속 키우는 것은 안전한 거친 파도 표현 방법이 아닙니다. 방향은 길이 1, 진폭은 0 이상, 파장은 양수여야 하며 NaN/무한대는 거부합니다. 입력 자체가 유한해도 너무 작은 파장에서 k가 오버플로할 수 있으므로 파생 주파수와 압축 값도 검사합니다.

## 7. 미분 → 접선 → 노멀

기울기는 `높이 변화 / 가로 이동`입니다. 두 점을 무한히 가까이 가져가면 그 지점에서의 기울기, 즉 미분을 얻습니다. 단순한 `y=sin(x)`의 기울기는 `cos(x)`입니다. 꼭대기에서는 높이가 최대여도 기울기는 0입니다.

Gerstner는 높이뿐 아니라 X/Z도 움직이므로 위치 벡터 전체를 미분합니다. 기준점의 X만 조금 움직이면 표면이 이어지는 방향 Tx, Z만 조금 움직이면 Tz를 얻습니다.

```
Tx = (1,0,0) + Σ ∂변위/∂x
Tz = (0,0,1) + Σ ∂변위/∂z
N  = normalize(cross(Tz,Tx))
```

기준 평면 성분 (1,0,0)/(0,0,1)은 각 파도마다 반복해서 더하면 안 됩니다. sinθ를 미분하면 cosθ와 θ의 미분이, cosθ를 미분하면 -sinθ와 θ의 미분이 곱해집니다. 코드의 `ak=A*k`, `qak=q*A*k`는 이 결과입니다. 위치에서 사용한 sin/cos 값을 미분에도 재사용합니다.

예를 들어 Tx.x의 파도 변화량은 `-q*A*k*dx*dx*sinθ`입니다. 원래 x 위치 변위의 `dx`에, θ를 x로 미분한 `k*dx`가 곱해져 dx가 두 번 등장합니다. Tx.y는 `A*k*dx*cosθ`입니다.

외적은 두 접선에 모두 수직인 방향입니다. 평면의 `cross((0,0,1),(1,0,0))`은 (0,1,0)이므로 이 순서를 사용합니다. 순서를 바꾸면 아래쪽 노멀이 됩니다.

`OceanVS.hlsl`은 계산한 월드 위치/노멀을 `OceanVSOutput`으로 전달합니다. GPU가 삼각형 내부에서 보간한 뒤 `OceanPS.hlsl`은 노멀을 다시 정규화합니다. 보간은 길이 1을 보장하지 않기 때문입니다. 노멀은 투영 행렬로 변환하지 않습니다. 이 구현의 빛/시선/노멀은 모두 월드 공간입니다.

## 8. Draw에서 Set하는 값: OceanRenderer::Draw

| 호출 | 값과 선행 조건 | 틀렸을 때의 예 |
|---|---|---|
| IASetInputLayout | POSITION0, R32G32B32_FLOAT, slot0, offset0, per-vertex | float3 위치를 다른 데이터로 해석 |
| IASetVertexBuffers | slot0, stride=12, offset=0 | 정점 간격이 어긋나 형상이 찢어짐 |
| IASetIndexBuffer | R32_UINT, offset0 | 정점 번호가 잘못 읽힘 |
| IASetPrimitiveTopology | TRIANGLELIST | 세 번호씩 삼각형으로 연결되지 않음 |
| VSSetShader | OceanVS | 기준 격자에 파도가 적용되지 않음 |
| VSSetConstantBuffers | slot0 = HLSL b0 | 행렬/시간/파도가 전달되지 않음 |
| RSSetState | solid 또는 wire, back cull, clockwise front | 앞면이 제거되면 바다가 안 보임 |
| PSSetShader | OceanPS | 물색/노멀 표시를 계산하지 못함 |
| PSSetConstantBuffers | slot0, VS와 독립적으로 바인딩 | VS에 연결했다고 PS에서 읽을 수는 없음 |
| OMSetDepthStencilState | depth on, write all, LESS, stencil off | 먼 삼각형이 가까운 파도를 덮음 |
| OMSetBlendState | blend off, 모든 RGBA 채널 기록 | 불필요한 투명 합성이나 채널 누락 |
| DrawIndexed | indexCount=393216, start=0, baseVertex=0 | 준비한 상태로 실제 그리기 실행 |

HS/DS/GS는 사용하지 않아 nullptr로 연결합니다. 현재 패스에는 텍스처 읽기가 없어 SRV와 sampler도 없습니다. `SetNormal`이라는 API는 없습니다. 노멀 계산과 사용은 우리가 작성한 VS/PS 내부의 일입니다.

## 9. 출력과 깊이: D3D11Renderer.cpp

swap chain의 back buffer로 RTV를 만들고 같은 크기의 D32_FLOAT 깊이 텍스처로 DSV를 만듭니다. 두 자원의 sample count는 1입니다. `OMSetRenderTargets`로 연결하고 viewport의 폭/높이와 깊이 [0,1]을 설정합니다.

카메라는 near=0.1m, far=1000m인 일반 투영을 사용합니다. 깊이는 1로 지우고 더 작은 값이 통과하는 LESS 테스트를 합니다. reverse-Z 규약을 혼용하지 않습니다.

ResizeBuffers 전에는 출력 바인딩과 기존 RTV 참조를 해제해야 합니다. 크기가 0인 최소화 상태에서는 자원 재생성과 Draw를 건너뜁니다. Windows 메시지 callback에서 발생한 예외는 기록한 후 Run으로 돌아와 처리합니다.

## 10. 물색: WaterLighting.hlsli / OceanPS.hlsl

첫 버전은 물 내부 색과 절차적 하늘 반사를 Fresnel로 섞고 태양 하이라이트를 더합니다. `reflect(-V,N)`은 눈에서 들어온 방향이 표면에서 어느 방향으로 반사되는지 계산합니다. 섬·배의 실제 장면 반사는 없습니다.

R 키의 잔물결은 픽셀에서 작은 접선 공간 기울기를 더하는 표현입니다. 정점/실루엣은 바뀌지 않습니다. 큰 파도의 정확한 해석적 노멀과 달리 작은 재질 디테일의 근사이며, 먼 거리에서는 제거해 깜빡임을 줄입니다.

물이라고 alpha blend가 반드시 필요한 것은 아닙니다. 여기서는 PS가 최종 표면색을 계산하고 alpha=1로 기록합니다. 배경을 읽는 굴절은 아직 없습니다. 추후 굴절을 넣을 때는 원본 장면 색·깊이와 물 출력 자원을 분리해야 합니다. 동일 subresource에 출력하면서 SRV로 읽을 수는 없습니다.

색 계산은 linear RGB로 합니다. 초기 RTV는 R8G8B8A8_UNORM이므로 PS 마지막에 sRGB 인코딩을 한 번 합니다. 높이/노멀 모드는 수치 관찰용 RGB를 그대로 출력합니다. exposure는 단순 배율이며 HDR/톤 매핑 패스는 아직 없습니다.

## 11. 검증과 현재 범위

`tests/OceanMath.Tests.ps1`은 격자 개수/범위/winding, 입력 검증, 손으로 계산 가능한 단일 파도, C++/HLSL 상수 배치, 셰이더 오류 진단을 검사합니다. WARP compute shader로 **실제 WaveMath.hlsli**를 실행하고 0/1/다중 파도 × 3시각 × 4위치 = 36개 결과를 CPU 위치 및 위치의 유한차분으로 구한 노멀과 비교합니다. 검증용 CS는 일반 렌더 프레임에서 실행하지 않습니다.

`tests/Renderer.Smoke.ps1`은 다른 작업 디렉터리에서 숨김 창을 실행해 리사이즈, 최소화 크기, 재로딩 성공/실패, 시간 정지, G 키의 형상/재질 독립 조작, 여덟 표시 화면과 D3D debug 메시지를 확인합니다. 캡처에서 실제 수면이 존재하는지도 검사합니다. 픽셀 검사는 화질 전체를 증명하지 않으므로 캡처도 눈으로 확인해야 합니다.

현재는 단계 1~4의 기초 렌더러입니다. 거품/물보라/선박/부력/항적/굴절/무한 바다 LOD는 포함하지 않았습니다. water.fx는 사용하지 않는 기존 빈 파일이고, 기존 buoyancy.h 및 Buoyancy.Tests.ps1은 보존된 이전 예제입니다. 현재 실행 파일은 --buoyancy-test를 지원하지 않습니다. 새로운 바다 검증 명령과 구분하세요.
