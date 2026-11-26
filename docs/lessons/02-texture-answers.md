# 학습 2단계 텍스처 설정 참고

## 정점 간격과 속성 위치

TextureLessonVertex는 position 12바이트와 uv 8바이트로 총 20바이트입니다. stride는 다음 정점까지의 거리이므로 sizeof(TextureLessonVertex)를 사용합니다. 정점 시작 위치는 버퍼의 0, 20, 40, 60바이트입니다.

InputLayout의 UV offset 12는 정점 하나 안에서 UV가 시작하는 위치입니다. stride와 offset은 역할이 다릅니다. sizeof는 구조체 크기를 구하지만 InputLayout의 형식과 offset까지 자동으로 맞춰 주지는 않습니다.

## 이미지와 샘플러 연결

HLSL의 Texture2D는 t0, SamplerState는 s0에 선언되어 있습니다. CPU에서도 PSSetShaderResources의 시작 슬롯을 0으로, PSSetSamplers의 시작 슬롯을 0으로 지정합니다. SRV는 읽을 이미지를 지정하고 샘플러는 필터링과 범위 밖 좌표 처리 방법을 지정합니다.

PSTexture는 UV에 4를 곱합니다. WRAP 샘플러이므로 같은 이미지가 각 축으로 네 번 반복됩니다.

## 색과 UV 표시

현재 이미지는 R 채널에 높이 형태의 값이 있고 G/B는 0입니다. PS가 원본 RGB를 반환하므로 빨간 패턴이 보입니다. 아직 높이 차이로 노멀을 만들거나 조명을 계산하지 않습니다.

PSUV는 이미지를 읽지 않고 보간된 UV를 빨강과 초록으로 표시합니다. U 키로 텍스처와 좌표 표시를 비교할 수 있습니다.