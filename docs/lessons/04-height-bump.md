# 학습 4단계 높이맵에서 노멀과 조명 계산하기

현재 버전 안내: 기본 화면은 9번 [정반사 단계](06-specular.md)입니다. 아래 설명은 이 단계에서 도입한 계산을 기준으로 하며, 공유 TextureLesson 상수 버퍼는 이후 카메라 데이터가 추가되어 현재 96바이트입니다.

7번을 누르면 정지한 범프 모드가 열립니다. 움직이는 범프맵은 8번입니다. 이번에는 정지한 물 표면에 작은 요철의 조명을 표시합니다. 기존 네 정점과 여섯 인덱스는 그대로이며, 노멀은 PS에서 픽셀마다 계산합니다. 이미지를 사용한 높이맵 범프 매핑 단계입니다.

| 키 | 화면 |
|---|---|
| 7 | 이번 단계로 이동 |
| H | 높이맵의 R 채널을 흑백으로 표시. 다시 누르면 조명으로 복귀 |
| N | 계산한 월드 노멀을 RGB로 표시. 다시 누르면 조명으로 복귀 |
| W | 실제 삼각형 연결선 |
| F5 | 저장한 원본 HLSL을 다시 컴파일 |
| 5 / 6 | 이전 정지 텍스처 / UV 스크롤 |

H와 N은 다른 화면으로 바로 전환할 수도 있습니다. 7번은 시간 0을 전달해 정지 상태를 유지합니다. Space 정지는 6/8번과 기존 바다 모드에서 사용합니다.

## 읽을 순서

1. TextureLesson.hlsl의 PSBumpHeight: R 채널을 높이로 해석합니다.
2. ReadBumpNormal의 네 Sample: 주변 높이를 읽습니다.
3. HeightBump.hlsli의 HeightBumpNormal: 높이 차이를 기울기로, 기울기를 노멀로 바꿉니다.
4. PSBumpNormal: 노멀을 색으로 확인합니다.
5. PSBumpLighting: 노멀과 빛 방향으로 밝기를 계산합니다.
6. TextureLesson.cpp의 ReloadShaders/Draw: PS 생성과 선택, 리소스 연결을 확인합니다.

## 높이값과 샘플 간격

WaterBumps2.tga는 RGB 노멀맵이 아닙니다. R 채널에 높이 형태의 데이터가 들어 있습니다. UNORM 이미지의 바이트 0~255는 셰이더에서 0~1로 읽힙니다. 높이 데이터에는 sRGB 디코딩을 적용하지 않습니다.

이미지 크기가 256×256이면 텍셀 하나의 UV 간격은 (1/256, 1/256)입니다. 코드에서는 GetDimensions로 실제 크기를 읽어 구합니다.

```hlsl
float2 texelUV = 1.0 / float2(width, height);
float2 sampleUV = ScrollUV(input.uv, scrollTimeSpeedTiling); // 7번은 시간 0
```

sampleUV에서 U를 한 텍셀 빼고 더하면 왼쪽·오른쪽 높이, V를 빼고 더하면 위쪽·아래쪽 높이를 얻습니다. 경계 밖은 기존 WRAP 샘플러가 반복해서 읽습니다. Sample은 기존 선형 필터와 밉맵을 사용하므로 화면에서는 필터링한 높이를 읽습니다. 멀리서는 요철이 약해질 수 있습니다.

## 두 높이로 기울기 구하기

왼쪽 높이가 0.4, 오른쪽이 0.6이라면 오른쪽으로 갈수록 높아집니다. 기울기는 높이 차이를 두 지점 사이 거리로 나눈 값입니다.

```hlsl
float dHeightDU = (right - left) / (2.0 * texelUV.x) * scrollTimeSpeedTiling.w;
```

현재 점의 양옆을 한 텍셀씩 떨어져 읽었으므로 전체 간격은 두 텍셀입니다. 이 방식을 중앙차분이라고 합니다. 미분 공식을 아는 함수 대신 이미지의 이웃 값으로 기울기를 근사합니다.

마지막에 반복 수를 곱하는 이유는 sampleUV = baseUV × tiling이기 때문입니다. 원래 UV가 조금 변할 때 이미지를 읽는 UV는 tiling배 더 빠르게 변합니다. V 방향도 같은 방식으로 계산합니다.

## 기울기를 노멀로 바꾸기

현재 20m 평면의 UV는 U가 +X, V가 -Z로 증가합니다. 따라서 원래 접선은 다음과 같습니다.

```text
tangentU = (20, 0, 0)
tangentV = (0, 0, -20)
```

접선은 이 문맥에서 단위 방향이 아닙니다. 원래 UV가 1 증가할 때 위치가 얼마나 변하는지를 나타냅니다. 높이 기울기에 BumpHeightScale을 곱해 미터로 해석하고, 각 접선의 Y 성분에 더합니다.

```hlsl
float3 bumpedU = tangentU + up * (dHeightDU * heightScale);
float3 bumpedV = tangentV + up * (dHeightDV * heightScale);
float3 normal = normalize(cross(bumpedU, bumpedV));
```

두 접선이 만드는 면에 수직인 방향을 cross로 구하고, normalize로 길이를 1로 맞춥니다. 양옆 높이가 같으면 기울기가 0이므로 원래 삼각형의 노멀이 나옵니다. 오른쪽이 높다면 노멀은 -X 쪽으로 기울어집니다. V는 -Z 방향이므로 V 경사와 Z 성분의 부호에도 이 배치가 반영됩니다.

BumpHeightScale = 0.08은 R 값 1.0을 높이 8cm로 해석한다는 뜻입니다. 실제 이미지의 높이 범위는 0~1 전체보다 좁으므로 실제 요철 높이 차이도 8cm보다 작습니다. 이 가상 높이의 접선만 조명에 사용하며 정점은 이동시키지 않습니다.

## 코드에서 실제 접선을 구하는 이유

ReadBumpNormal은 위의 (20,0,0), (0,0,-20)을 하드코딩하지 않습니다. 원래 꼭짓점의 높이를 수정해도 해당 삼각형의 방향이 반영되도록 보간된 월드 위치와 UV에서 접선을 구합니다.

PS의 ddx/ddy는 화면상 이웃 픽셀 사이 값의 변화를 GPU가 계산하는 기능입니다. 높이맵의 좌우를 Sample하는 것과는 별개입니다. 위치 변화와 UV 변화 사이에는 다음 관계가 있습니다.

```text
positionDX = tangentU × uvDX.x + tangentV × uvDX.y
positionDY = tangentU × uvDY.x + tangentV × uvDY.y
```

이 두 식을 풀어서 tangentU와 tangentV를 얻는 부분이 determinant와 그 아래 두 줄입니다. 처음에는 '현재 삼각형의 원래 U/V 접선을 얻는 부분'으로 읽고, 위의 평평한 20m 예제로 노멀 계산부터 이해하면 됩니다. 현재 메쉬처럼 면적과 UV 면적이 있는 삼각형이 전제입니다. UV가 한 점이나 한 직선으로 겹치는 메쉬에는 별도 처리가 필요합니다.

현재 정점 위치는 월드 좌표이고 별도의 World 행렬은 없습니다. 나중에 World 변환을 추가하면 PS에 전달하는 worldPosition에도 그 변환을 적용해야 합니다.

## 노멀과 조명 출력

노멀의 각 성분은 -1~1이므로 N 화면에서는 N × 0.5 + 0.5로 0~1에 대응시킵니다. 위쪽 (0,1,0)은 (0.5,1,0.5), 즉 연두색으로 보입니다. 이 화면의 RGB는 방향을 보기 위한 값입니다.

조명 화면은 표면에서 광원을 향하는 단위벡터 L과 노멀 N의 내적을 사용합니다.

```hlsl
float diffuse = saturate(dot(normal, toLight));
float3 linearColor = waterColor * (0.15 + 0.85 * diffuse);
```

N과 L이 같은 방향이면 밝아지고 직각이면 확산광은 0입니다. saturate는 음수와 1 초과를 잘라냅니다. 0.15는 빛을 등져도 완전히 검어지지 않게 더한 단순한 주변광입니다. 반사·하이라이트·그림자는 아직 추가하지 않았습니다.

현재 RTV는 R8G8B8A8_UNORM이라 자동 sRGB 인코딩이 없습니다. 조명은 선형 RGB로 계산하고, PSBumpLighting의 마지막 부분에서 한 번 인코딩합니다. 높이/노멀 표시 화면은 데이터 확인용 값을 직접 출력합니다.

## Direct3D 연결은 어떻게 바뀌는가

| 항목 | 이번 단계 |
|---|---|
| 정점/인덱스 버퍼 | 기존 위치+UV, stride 20바이트, 인덱스 6개 재사용 |
| InputLayout | POSITION offset 0, TEXCOORD offset 12 유지 |
| VS 출력 | UV 외에 worldPosition 추가. 정점 버퍼에 속성을 추가한 것은 아님 |
| 상수 버퍼 | 기존 80바이트 유지. VS b0의 행렬 사용. PS b0의 반복 수와 시간 0 사용 |
| 텍스처/SRV | 기존 RGBA8_UNORM 높이 이미지, PS t0 |
| 샘플러 | 기존 선형 필터/밉맵/WRAP, PS s0 |
| PS | PSBumpLighting / PSBumpHeight / PSBumpNormal 선택 |
| CS/GS | 이번 렌더링에서는 사용하지 않음 |

노멀은 PS 안에서 계산하므로 VSOutput에 노멀을 추가하지 않습니다. 대신 VS가 위치와 UV를 보내고 rasterizer가 보간한 값을 PS가 받아 사용합니다. 픽셀마다 작은 요철을 만들기 때문에 정점이 네 개여도 그 요철에 맞는 밝기를 표시할 수 있습니다. 외곽선, 실제 수면 높이와 부력은 여전히 원래 삼각형을 기준으로 합니다.

## 값을 바꿔서 볼 위치

TextureLesson.hlsl의 BumpHeightScale은 요철 강도입니다. 반복 수는 TextureLesson.cpp의 scrollTimeSpeedTiling.w에 전달하는 4.0f입니다. PSBumpLighting의 toLight는 빛 방향, waterColor는 물의 기본색입니다. HLSL을 저장하고 프로그램 창에서 F5를 누르면 반영됩니다.

검사용 BumpValidationCS.hlsl은 같은 노멀 함수를 GPU에서 실행해 알려진 경사의 결과와 비교하는 자동 검사 전용입니다. 실제 그리기 경로에 CS가 추가된 것은 아닙니다.
