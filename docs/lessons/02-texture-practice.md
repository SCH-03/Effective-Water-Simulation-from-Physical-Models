# 학습 2단계 UV와 텍스처 연결하기

이번 목표는 완성된 물을 만드는 것이 아니라, 네 정점에 UV를 붙이고 이미지가 화면까지 오는 경로를 추적하는 것입니다. 정점 데이터, InputLayout, 셰이더 슬롯과 샘플러가 어떻게 연결되는지 살펴봅니다.

## 시작 화면

빌드하고 실행한 뒤 5번 텍스처 모드를 선택합니다. 현재 기본 화면은 [3단계 UV 스크롤](03-uv-scroll-practice.md)인 6번입니다.

| 입력 | 관찰 대상 |
|---|---|
| 5 | 이번 수업의 텍스처 평면 |
| U | 텍스처 대신 UV를 색으로 표시하거나 복귀 |
| W | 삼각형의 실제 연결선 |
| 0 | 이전 수업의 상수색 평면 |
| F5 | 현재 학습 모드의 원본 HLSL 재컴파일 |

마우스 회전과 줌은 그대로입니다. 1~4는 기존 바다 모드입니다. 사용자가 수정한 첫 평면의 색상과 0번 정점 Y=3은 보존했습니다. 두 수업이 같은 위치를 사용하므로 이전에 올린 꼭짓점이 이번에도 올라가 있습니다. 이것을 텍스처 때문에 생긴 변형과 혼동하지 마세요.

## 이번에 추가된 데이터

첫 수업의 OceanVertex는 그대로 남겨 두고, 이번 수업용 구조체를 별도로 만들었습니다.

```cpp
struct TextureLessonVertex {
    XMFLOAT3 position; // 12바이트
    XMFLOAT2 uv;       // 8바이트
};
```

| 항목 | 첫 수업 0번 | 이번 수업 5번 |
|---|---|---|
| 정점 하나 | 위치 12바이트 | 위치와 UV 20바이트 |
| 정점 버퍼 전체 | 4×12 = 48바이트 | 4×20 = 80바이트 |
| 인덱스 버퍼 | 6×4 = 24바이트 | 같은 24바이트 |
| VS 입력 | POSITION | POSITION과 TEXCOORD |
| 픽셀 입력 | 없음 | VS에서 전달되어 보간된 UV   |

UV는 이미지 위의 좌표입니다. 여기서는 왼쪽 위가 (0,0), 오른쪽 아래가 (1,1)입니다. 네 점에 (0,1), (1,1), (0,0), (1,0)을 지정했습니다. 이미지 로더는 TGA의 위/아래 원점을 위쪽 첫 행으로 통일합니다.

```text
정점 데이터의 UV
    ↓ InputLayout의 TEXCOORD, offset 12
VS의 float2 uv
    ↓ VSOutput의 TEXCOORD0
삼각형 내부 보간
    ↓ PS의 input.uv
Texture2D.Sample(샘플러, UV)
    ↓ 읽어온 RGB를 화면에 표시
```
  
## 읽을 코드의 순서

1. `simulator/lessons/TextureLesson.h`: 구조체 안에서 UV가 어디에 있는지 봅니다.
2. `TextureLesson.cpp`의 `Initialize`: 네 위치에 UV를 붙이는 배열을 봅니다.
3. `ReloadShaders`: InputLayout의 POSITION/TEXCOORD 형식과 offset을 봅니다.
4. `Draw`: stride, PSSetShaderResources, PSSetSamplers를 봅니다.
5. `simulator/shaders/TextureLesson.hlsl`: VS에서 PS까지 UV가 이어지는지 봅니다.

이미지 파일은 사용자 지정 TGA를 그대로 복사한 `assets/WaterBumps2.tga`입니다. TGA 파일 해석은 graphics/TgaImage.cpp에 분리했습니다. 지금은 이미지 로딩 함수가 width/height/RGBA를 반환한다는 점부터 이해하면 됩니다.

## 텍스처가 빨간색으로 보이는 이유

화면의 패턴 색을 확인하고 U를 눌러 UV 표시와 비교합니다.

먼저 답할 질문:

1. 현재 PS는 고정된 색을 반환하는가, 이미지에서 읽은 값을 반환하는가? PSTexture 은 이미지 PSUV는 UV좌표값을 R G 값으로 사용
2. U를 눌렀을 때 빨강/초록은 각각 어떤 좌표를 나타내는가? U/V
3. 원본 이미지의 R/G/B를 그대로 표시하면 화면은 어떤 색이어야 하는가? 빨강과 검정
4. 이미지를 흑백 높이로 보고 싶다면 어떤 채널을 세 색 성분에 복사해야 하는가? R

PSTexture에서 타일 좌표는 UV×4입니다. PSUV는 곱하기 전 UV를 표시합니다. 따라서 UV 화면은 하나의 매끄러운 그라데이션이고, 텍스처 화면은 가로/세로 4회 반복됩니다. 범프맵은 아직 노멀로 변환하지 않았습니다.

설정의 의미는 [참고 설명](02-texture-answers.md)에서 확인할 수 있습니다. 다음 [3단계](03-uv-scroll-practice.md)는 UV 스크롤입니다.
