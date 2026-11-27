# Height bump lesson implementation plan

**Goal:** 높이맵의 네 이웃에서 노멀을 계산하고 정지한 물 표면에 확산 조명을 적용한다.

**Architecture:** 기존 TextureLesson의 VB, IB, t0, s0, 80바이트 CB를 재사용한다. 7번 모드에 별도 PS를 추가하며 H/N 키로 높이/노멀을 관찰한다. 기울기는 텍셀 간격과 타일링을 반영하며 실제 삼각형의 UV 접선을 사용한다.

**Constraints:** 의도적 오류 선택 분기를 추가하지 않는다. 기존 색상/정점 수정은 보존한다. 전체 C++/HLSL의 공백과 줄바꿈은 clang-format 설정으로 통일한다. 커밋은 요청되지 않았으므로 하지 않는다.

- [x] 7번 모드와 높이/노멀/조명 출력의 smoke 검사를 먼저 추가하고 실패를 확인한다.
- [x] HeightBump.hlsli와 세 PS를 추가하고 TextureLesson/App에 연결한다. 노멀은 PS, 위치 변환은 VS에서 수행한다.
- [x] .clang-format을 추가하고 프로젝트/테스트의 C++ 및 HLSL을 정리한다.
- [x] 4단계 학습 문서에 계산식, 단위, 바인딩, 읽을 순서를 설명한다.
- [x] GPU 수학 검사, Debug/Release 빌드와 smoke 검사 및 캡처를 확인한다.

진행 판단: 직전 답변의 네 단계와 사용자의 진행 요청을 구현 기준으로 사용한다. 노멀맵을 새로 굽거나 CS로 미리 계산하는 대안은 이번 PS 학습 범위를 늘리므로 사용하지 않는다.

검증 결과: 구현 전 smoke에서 Bump lesson key failed를 확인했다. 구현 후 Debug/Release 수학 검사와 렌더러 smoke가 통과했다. 17/18/19 캡처의 해시가 서로 다르고 17/20은 같아 출력 구분과 정지 동작을 확인했다. D3D 경고/오류는 없었다. clang-format 검사에서 C++/HLSL 35개 파일이 통과했다. 별도 읽기 전용 코드 검토에서 수정할 결함은 발견되지 않았다.
