# 학습 3단계 시간으로 UV 움직이기

이번에는 이미지를 읽는 좌표에 시간값을 더합니다. 메쉬와 UV 버퍼를 매 프레임 수정하지 않고, PS가 읽는 위치를 바꿉니다. 물의 정점 높이, 실제 해류, 노멀과 부력은 아직 계산하지 않습니다.

## 시작과 비교

6번을 누르면 UV 스크롤 모드입니다. 현재 기본 화면은 [4단계 높이맵 노멀과 조명](04-height-bump.md)인 7번입니다.

| 입력 | 확인할 내용 |
|---|---|
| 6 | 시간이 흐르는 UV 스크롤 |
| 5 | 같은 이미지의 정지한 텍스처 |
| U | 5번은 원래 UV, 6번은 움직이는 샘플 좌표의 소수 부분을 색으로 표시 |
| Space | 6번의 시간 정지와 재개 |
| F5 | 원본 TextureLesson.hlsl과 include한 HLSL 재컴파일 |
| 0 | 첫 평면 수업 |

카메라를 움직여도 정점이 움직이는 것과 텍스처 패턴이 움직이는 것을 구분해 보세요. HLSL만 수정하면 저장 후 프로그램 창 F5, C++ 변경은 빌드·재실행으로 반영합니다.

## 이번 데이터 흐름

```text
App의 매 프레임 경과 시간 dt
    ↓ 누적하고, 정지 중에는 더하지 않음
scrollTime_ (누적 초)
    ↓ TextureLesson::Draw
TextureLessonFrame의 float4
    ↓ Map → memcpy → Unmap
VS b0와 PS b0에 각각 연결
    ↓ PSScroll
기존 UV × 반복 수 + 속도 × 누적 초
    ↓ Texture2D.Sample
이전과 같은 이미지에서 다른 위치를 읽음
```

dt는 직전 프레임 이후 경과한 초이고, scrollTime_은 그 값을 누적한 데모 시간입니다. 두 값은 다릅니다. 기존 앱은 긴 프레임의 dt를 최대 0.05초로 제한하므로 이 시간은 항상 벽시계와 똑같이 진행하는 시각은 아닙니다. 이번 단계에서는 물리 시뮬레이션용 고정 스텝을 도입하지 않습니다.

## 읽을 코드

1. App::DrawFrame의 `scrollTime_ += dt`를 봅니다. 6번 모드에서 멈추지 않았을 때만 더합니다.
2. TextureLesson.h의 TextureLessonFrame을 봅니다. 기존 행렬 뒤에 float4가 붙었습니다.
3. TextureLesson::Draw에서 이 값을 CPU에서 만들고 CB로 복사하는 부분을 봅니다.
4. VSSetConstantBuffers와 PSSetConstantBuffers를 각각 봅니다.
5. TextureLesson.hlsl의 PSScroll과 TextureScroll.hlsli의 ScrollUV를 읽습니다.

## 바뀐 상수 버퍼

| 데이터 | 바이트 위치 | 크기 |
|---|---:|---:|
| viewProjection | 0 | 64 |
| scrollTimeSpeedTiling | 64 | 16 |
| 전체 | 0 | 80 |

정점은 여전히 위치+UV의 20바이트입니다. 정점 버퍼 80바이트와 이번 상수 버퍼 80바이트는 우연히 크기만 같고 역할이 다릅니다. 첫 수업 0번의 별도 CB는 여전히 행렬만 있는 64바이트입니다. 5번과 6번은 확장한 TextureLesson의 CB를 공유합니다.

float4의 구성은 다음과 같습니다.

```cpp
scrollTimeSpeedTiling = {
    timeSeconds, // x: 누적 초
    0.08f,       // y: U 방향 샘플 좌표 변화량 / 초
    0.02f,       // z: V 방향 샘플 좌표 변화량 / 초
    4.0f         // w: 한 변의 반복 수
};
```

CPU 구조체에 값을 추가하는 것만으로 끝나지 않습니다. ByteWidth, 복사할 크기, HLSL cbuffer의 순서, 값을 읽는 단계의 바인딩까지 일치해야 합니다. 테스트는 실제 HLSL의 크기 80과 새 필드 offset 64를 검사합니다.

## UV 식을 숫자로 확인하기

```hlsl
sampleUV = baseUV * tiling + speed * seconds;
```

baseUV=(0.25,0.75), tiling=4, speed=(0.08,0.02)라면 시간이 0일 때 (1,3)을 읽고, 2초에는 (1.16,3.04)를 읽습니다. 이미지는 그대로이고 읽는 좌표가 바뀝니다. 좌표가 0~1을 벗어나도 WRAP 샘플러가 반복해서 읽습니다.

5번은 기존 PSTexture, 6번은 새 PSScroll을 선택합니다. 따라서 5번 전용 PS 반환색을 수정한 것이 6번에도 자동 적용되는 것은 아닙니다. PSScroll은 처음에는 원본 RGB를 표시합니다. 흑백으로 바꿔 보는 것은 그대로 할 수 있습니다.

U를 누르면 PSScrollUV가 frac(sampleUV)를 색으로 표시합니다. frac은 정수 부분을 제거해 좌표의 반복 구간을 관찰하기 위한 것입니다. 실제 이미지 샘플링은 별도로 frac하지 않고 WRAP에 맡깁니다.

## 먼저 해볼 관찰

1. 5번과 6번을 번갈아 보며 도형과 텍스처 중 무엇이 변하는지 적습니다.
2. 6번에서 U를 눌러, 이미지가 아닌 좌표 자체도 움직이는지 봅니다.
3. Space로 멈춘 뒤 카메라를 움직입니다. 시간 정지와 카메라 정지가 같은지 확인합니다.
4. `speed`가 양수이면 이미지의 무늬도 같은 방향으로 움직일 것 같은지 먼저 예상합니다. 화면 좌우만 보지 말고 UV 방향을 기준으로 생각합니다.

시간 전달과 이동 방향에 대한 [참고 설명](03-uv-scroll-answers.md)을 확인할 수 있습니다. 다음 단계는 이미지의 주변 높이 차이로 작은 물결 노멀을 구하는 것입니다.
