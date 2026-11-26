#pragma once

// 0: 정상 비교, 1~3: 시간/상수 버퍼/방향에 관한 학습 3단계 실습.
// 한 번에 한 사례를 선택하고 C++ 빌드 후 다시 실행한다.
namespace ScrollPractice {
    inline constexpr unsigned Case = 0;
    static_assert(Case <= 3, "Choose scroll practice 0..3.");
}
