#include "TgaImage.h"
#include <fstream>
#include <stdexcept>

TgaImage LoadTgaRgba(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    const auto fail = [&](const char* reason) { return std::runtime_error(path.u8string() + ": " + reason); };
    if (!file)
        throw fail("Cannot open TGA image.");
    unsigned char header[18]{};
    if (!file.read(reinterpret_cast<char*>(header), sizeof(header)))
        throw fail("Truncated TGA header.");
    if (header[1] != 0 || header[2] != 2 || (header[16] != 24 && header[16] != 32) ||
        (header[17] & 0xc0) != 0)
        throw fail("This lesson supports uncompressed 24/32-bit true-color TGA only.");
    TgaImage image;
    image.width = uint32_t(header[12]) | (uint32_t(header[13]) << 8);
    image.height = uint32_t(header[14]) | (uint32_t(header[15]) << 8);
    if (!image.width || !image.height || image.width > 8192 || image.height > 8192)
        throw fail("TGA dimensions must be 1..8192.");
    const unsigned channels = header[16] / 8;
    std::vector<unsigned char> source(size_t(image.width) * image.height * channels);
    file.seekg(header[0], std::ios::cur); // 선택적인 이미지 ID를 건너뛴다.
    if (!file.read(reinterpret_cast<char*>(source.data()), std::streamsize(source.size())))
        throw fail("Truncated TGA pixels.");
    image.rgba.resize(size_t(image.width) * image.height * 4);
    for (uint32_t y = 0; y < image.height; ++y)
        for (uint32_t x = 0; x < image.width; ++x)
        {
            const uint32_t targetY = (header[17] & 0x20) ? y : image.height - 1 - y;
            const uint32_t targetX = (header[17] & 0x10) ? image.width - 1 - x : x;
            const size_t src = (size_t(y) * image.width + x) * channels;
            const size_t dst = (size_t(targetY) * image.width + targetX) * 4;
            image.rgba[dst] = source[src + 2]; // TGA의 BGR을 RGBA로 재배열
            image.rgba[dst + 1] = source[src + 1];
            image.rgba[dst + 2] = source[src];
            image.rgba[dst + 3] = channels == 4 ? source[src + 3] : 255;
        }
    return image;
}
