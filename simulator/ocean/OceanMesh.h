#pragma once
#include <DirectXMath.h>
#include <cstdint>
#include <vector>

// GPU input: POSITION float3. 기준 평면만 저장하며 노멀/UV는 셰이더에서 구한다.
struct OceanVertex
{
    DirectX::XMFLOAT3 position;
};

static_assert(sizeof(OceanVertex) == 12);

struct OceanMeshData
{
    std::vector<OceanVertex> vertices;
    std::vector<uint32_t> indices;
};

OceanMeshData BuildOceanGrid(uint32_t cells, float extentMeters);
// 학습 1단계: 반복문 없이 네 점과 삼각형 두 개의 연결을 직접 적는다.
OceanMeshData BuildLessonPlane();
