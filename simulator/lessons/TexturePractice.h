#pragma once

// 한 번에 한 사례만 실행한다. 변경 후 C++ 빌드/재실행이 필요하다.
// 0: 정상 비교 화면, 1~3: 학습 문서의 문제 상황 재현.
// 먼저 화면을 관찰하고 docs/lessons/02-texture-practice.md의 질문에 답해 보자.
namespace TexturePractice {
    inline constexpr unsigned Case = 0;
    static_assert(Case <= 3, "Choose texture practice 0..3.");
}
