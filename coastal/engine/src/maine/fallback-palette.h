#pragma once

#include <array>

namespace fallout::maine {
struct FallbackPalette {
    static constexpr int colorLimit = 229;
    std::array<unsigned char, 256 * 3> colors{};
    std::array<unsigned char, 32768> lookup{};
};

inline FallbackPalette makeFallbackPalette()
{
    FallbackPalette result;
    constexpr int levels[]{0, 12, 24, 38, 50, 63};
    int index = 1;
    for (int red : levels) {
        for (int green : levels) {
            for (int blue : levels) {
                result.colors[3 * index] = red;
                result.colors[3 * index + 1] = green;
                result.colors[3 * index + 2] = blue;
                ++index;
            }
        }
    }
    for (; index < FallbackPalette::colorLimit; ++index) {
        const int gray = (index - 216) * 63 / 13;
        for (int component = 0; component < 3; ++component) {
            result.colors[3 * index + component] = gray;
        }
    }

    // Index zero is transparent; 229–255 belong to the palette animator.
    for (int rgb = 0; rgb < 32768; ++rgb) {
        const int red = (rgb >> 10) * 63 / 31;
        const int green = ((rgb >> 5) & 31) * 63 / 31;
        const int blue = (rgb & 31) * 63 / 31;
        int best = 1;
        int bestError = 3 * 64 * 64;
        for (int candidate = 1; candidate < FallbackPalette::colorLimit; ++candidate) {
            const int dr = red - result.colors[3 * candidate];
            const int dg = green - result.colors[3 * candidate + 1];
            const int db = blue - result.colors[3 * candidate + 2];
            const int error = dr * dr + dg * dg + db * db;
            if (error < bestError) {
                best = candidate;
                bestError = error;
            }
        }
        result.lookup[rgb] = best;
    }
    return result;
}
} // namespace fallout::maine
