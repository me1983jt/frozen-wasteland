#include "maine/enhanced-display.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>

int main()
{
    using fallout::maine::scaleDisplay2x;
    using fallout::maine::scaleDisplayRegion2x;
    constexpr int width = 7;
    constexpr int height = 5;
    constexpr int sourceStride = 9;
    constexpr int destinationStride = 16;
    std::array<std::uint32_t, sourceStride * height> source{};
    std::array<std::uint32_t, destinationStride * height * 2> oldFrame{};
    auto fullFrame = oldFrame;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            source[y * sourceStride + x] = (x / 2 + y / 2) % 3;
        }
    }

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            assert(scaleDisplay2x(source.data(), width, height, sourceStride, oldFrame.data(), destinationStride));
            auto partialFrame = oldFrame;
            auto& pixel = source[y * sourceStride + x];
            pixel = (pixel + 1) % 3;
            const int left = std::max(0, x - 1);
            const int top = std::max(0, y - 1);
            const int right = std::min(width, x + 2);
            const int bottom = std::min(height, y + 2);
            auto* destination = partialFrame.data() + 2 * top * destinationStride + 2 * left;
            assert(scaleDisplayRegion2x(source.data(), width, height, sourceStride,
                destination, destinationStride, left, top, right, bottom));
            assert(scaleDisplay2x(source.data(), width, height, sourceStride, fullFrame.data(), destinationStride));
            assert(partialFrame == fullFrame);
        }
    }
}
