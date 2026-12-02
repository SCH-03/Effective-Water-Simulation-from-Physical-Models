#include "OceanMesh.h"
#include <cmath>
#include <stdexcept>

OceanMeshData BuildLessonPlane()
{
    OceanMeshData mesh;
    // XZ 평면 위 20m×20m 사각형. 모든 점의 높이 Y는 0이다.
    // 번호: 2 ---- 3   (+Z)
    //       |      |
    //       0 ---- 1   (-Z), 오른쪽이 +X
    mesh.vertices = {
        {{-10.0f, 0.0f, -10.0f}}, // 0
        {{10.0f, 0.0f, -10.0f}},  // 1
        {{-10.0f, 0.0f, 10.0f}},  // 2
        {{10.0f, 0.0f, 10.0f}}    // 3
    };
    // 점 세 개가 삼각형 하나다. 두 삼각형은 1번-2번 변을 공유한다.
    mesh.indices = {0, 2, 1, 1, 2, 3};
    return mesh;
}

OceanMeshData BuildOceanGrid(uint32_t cells, float extentMeters)
{
    // 한변의 폭(cells)이 0 이거나 16384보다 크거나 
    if (cells == 0 || cells > 16384 || !std::isfinite(extentMeters) || extentMeters <= 0)
        throw std::invalid_argument("Grid requires 1..2048 cells and a positive finite extent.");
    
    OceanMeshData mesh;
    const uint32_t side = cells + 1;                    // 한 변의 정점 개수
    mesh.vertices.reserve(size_t(side) * side);         // 전체 정점 수  / reverse : vector컨테이너의 메모리공간을 미리 확보하는 함수. 
    mesh.indices.reserve(size_t(cells) * cells * 6);    // 인덱스 버퍼에 저장할 총 정점번호 개수 / 사각형 하나당 6개의 인덱스정점번호를 지님.  
    for (uint32_t z = 0; z <= cells; ++z)
        for (uint32_t x = 0; x <= cells; ++x)
            mesh.vertices.push_back(
                {{(float(x) / cells - 0.5f) * extentMeters, 0, (float(z) / cells - 0.5f) * extentMeters}});
    
    for (uint32_t z = 0; z < cells; ++z)
        for (uint32_t x = 0; x < cells; ++x)
        {
            const uint32_t a = z * side + x, b = a + 1, c = a + side, d = c + 1;
            // cross(c-a,b-a) points +Y: 수면 위쪽 면의 winding.
            mesh.indices.insert(mesh.indices.end(), {a, c, b, b, c, d});
        }
    
    return mesh;
}
