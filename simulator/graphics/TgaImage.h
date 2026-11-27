#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

struct TgaImage
{
    uint32_t width = 0, height = 0;
    std::vector<unsigned char> rgba; // 첫 행이 위쪽, 채널은 R/G/B/A 순서
};

// 이번 자료의 비압축 true-color TGA(24/32bit)만 지원한다.
TgaImage LoadTgaRgba(const std::filesystem::path& file);
