#pragma once

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string_view>

#include "art.h"
#include "maine/fallback-font.h"
#include "obj_types.h"

namespace fallout::maine {

struct ActionFrame {
    short width;
    short height;
    short x = 0;
    short y = 0;
    std::string_view label{};
    bool selected = false;
};

inline ActionFrame actionFrame(int fid)
{
    if (FID_TYPE(fid) != OBJ_TYPE_INTERFACE) return {};
    const int id = fid & 0xFFF;
    switch (id) {
    case 0:
    case 266: return {1, 1};
    case 1:
    case 249: return {32, 16, 0, 7};
    case 250: return {29, 23, 14, 22};
    case 251:
    case 293: return {21, 21, 0, 10};
    case 282: return {69, 62};
    case 283: return {69, 262};
    case 284: return {50, 21, 15, 10};
    case 285: return {29, 23};
    case 286: return {31, 18, 15, 17};
    }
    constexpr int normalIds[]{253, 255, 257, 259, 261, 263, 265, 302, 304, 435};
    constexpr std::string_view labels[]{
        "Cancel", "Drop", "Pack", "Look", "Turn", "Talk", "Use", "Unload", "Skill", "Push",
    };
    for (int row = 0; row < 10; ++row) {
        if (id == normalIds[row] || id == normalIds[row] - 1) {
            return {40, 26, 0, 0, labels[row], id != normalIds[row]};
        }
    }
    return {};
}

inline int actionFrameSize(const ActionFrame& frame)
{
    return sizeof(Art) + sizeof(ArtFrame) + frame.width * frame.height;
}

inline void paintActionFrame(int id, const ActionFrame& frame, unsigned char* pixels, const unsigned char* palette)
{
    const auto color = [&](int red, int green, int blue) {
        return std::max<unsigned char>(1, palette[(red << 10) | (green << 5) | blue]);
    };
    const auto ink = color(31, 27, 19);
    const auto rim = color(23, 14, 7);
    const auto shade = frame.selected ? color(14, 10, 5) : color(7, 6, 5);

    memset(pixels, 0, frame.width * frame.height);
    if (!frame.label.empty()) {
        for (int y = 2; y < frame.height - 2; ++y) {
            for (int x = 1; x < frame.width - 1; ++x) {
                const int edge = (x == 1 || x == frame.width - 2) ? 1 : 0;
                if (edge && (y == 2 || y == frame.height - 3)) continue;
                pixels[y * frame.width + x] = edge || y == 2 || y == frame.height - 3 ? rim : shade;
            }
        }
        int labelWidth = 0;
        for (unsigned char ch : frame.label) labelWidth += fallbackGlyphs[ch].width + 1;
        int left = (frame.width - labelWidth + 1) / 2;
        const int top = (frame.height - fallbackFontHeight) / 2;
        for (unsigned char ch : frame.label) {
            const auto& glyph = fallbackGlyphs[ch];
            for (int y = 0; y < fallbackFontHeight; ++y) {
                for (int x = 0; x < glyph.width; ++x) {
                    const int column = left + x;
                    if (column >= 1 && column < frame.width - 1 && (glyph.rows[y] & (1u << x))) {
                        pixels[(top + y) * frame.width + column] = ink;
                    }
                }
            }
            left += glyph.width + 1;
        }
        return;
    }

    // The large menu, pick and hit frames are canvases filled by the game.
    for (int y = 0; y < frame.height; ++y) {
        for (int x = 0; x < frame.width; ++x) {
            if (id == 1 || id == 249) {
                const int distance = std::abs(2 * x - 31) + 2 * std::abs(2 * y - 15);
                if (distance >= 25 && distance <= 34) pixels[y * frame.width + x] = rim;
            } else if (id == 250 || id == 285) {
                const int tip = id == 285 ? frame.width - 1 - x : x;
                if (tip < 14 && std::abs(y - 10) <= tip / 2) pixels[y * frame.width + x] = ink;
            } else if (id == 286) {
                // A gloved pointing hand. Keep the pointer tip beside the native hotspot.
                const bool finger = x >= 1 && x < 18 && y >= 1 && y <= 5;
                const bool glove = x >= 10 && x <= 26 && y >= 5 && y <= 13
                    && (x >= 15 || y <= 10) && (x <= 22 || y >= 7);
                const bool cuff = x >= 24 && x <= 29 && y >= 8 && y <= 15;
                if (finger || glove || cuff) {
                    pixels[y * frame.width + x] = cuff ? rim : y <= 3 || (glove && y <= 8) ? ink : shade;
                }
            } else if (id == 251 || id == 293) {
                const int dx = std::abs(x - 10);
                const int dy = std::abs(y - 10);
                if ((dx == 0 && dy >= 4) || (dy == 0 && dx >= 4)
                    || (id == 293 && dx + dy == 3)) pixels[y * frame.width + x] = ink;
            }
        }
    }
}

inline void writeActionArt(int fid, ActionFrame dimensions, unsigned char* data, const unsigned char* palette)
{
    Art art{};
    art.field_0 = 4;
    art.framesPerSecond = 10;
    art.frameCount = 1;
    std::fill_n(art.xOffsets, 6, dimensions.x);
    std::fill_n(art.yOffsets, 6, dimensions.y);
    const ArtFrame frame{dimensions.width, dimensions.height, dimensions.width * dimensions.height, 0, 0};
    art.dataSize = sizeof(frame) + frame.size;
    std::memcpy(data, &art, sizeof(art));
    std::memcpy(data + sizeof(art), &frame, sizeof(frame));
    paintActionFrame(fid & 0xFFF, dimensions, data + sizeof(art) + sizeof(frame), palette);
}

} // namespace fallout::maine
