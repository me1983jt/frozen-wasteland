#pragma once

#include "maine/action-art.h"
#include <array>
#include <iterator>

#include "maine/york-replacement-pixels.h"
#include "maine/york-roof-door-pixels.h"
#include "maine/original-scenery-data.h"

namespace fallout::maine {

struct YorkReplacement {
    ActionFrame dimensions{};
    short fps = 0;
    const unsigned char (*colors)[3] = nullptr;
    const unsigned char* pixels = nullptr;
    std::size_t colorCount = 0;
};

template <std::size_t Width, std::size_t Height, std::size_t Colors, std::size_t Pixels>
constexpr YorkReplacement yorkFrame(short x, short y, short fps,
    const unsigned char (&colors)[Colors][3], const unsigned char (&pixels)[Pixels])
{
    static_assert(Pixels == Width * Height);
    static_assert(Colors <= 256);
    return {{Width, Height, x, y}, fps, colors, pixels, Colors};
}

inline constexpr int yorkStoreDoorFid = (OBJ_TYPE_SCENERY << 24) | 408;

inline constexpr YorkReplacement yorkDoorFrames[]{
    yorkFrame<37, 85>(0, 0, 9, york_door_0_colors, york_door_0_pixels),
    yorkFrame<38, 77>(-1, -7, 9, york_door_1_colors, york_door_1_pixels),
    yorkFrame<34, 75>(1, -2, 9, york_door_2_colors, york_door_2_pixels),
    yorkFrame<29, 76>(2, 1, 9, york_door_3_colors, york_door_3_pixels),
    yorkFrame<23, 75>(3, -1, 9, york_door_4_colors, york_door_4_pixels),
    yorkFrame<17, 75>(3, 0, 9, york_door_5_colors, york_door_5_pixels),
    yorkFrame<11, 75>(3, 0, 9, york_door_6_colors, york_door_6_pixels),
};

inline constexpr unsigned char yorkLampColors[][3] = {
    {0, 0, 0}, {43, 45, 43}, {76, 79, 75}, {104, 104, 92},
    {111, 88, 58}, {141, 142, 132},
};

inline constexpr auto yorkLampPixels = [] {
    std::array<unsigned char, 29 * 79> pixels{};
    for (int y = 0; y < 79; ++y) {
        for (int x = 0; x < 29; ++x) {
            const int distance = x > 14 ? x - 14 : 14 - x;
            unsigned char color = 0;
            if (y >= 3 && y <= 15 && distance <= 13 - (y > 8 ? y - 8 : 8 - y)) {
                color = y < 7 && distance < 8 ? 5 : y < 12 ? 2 : 1;
            } else if (y > 15 && y < 72 && distance < 3) {
                color = x == 13 ? 3 : x < 13 ? 2 : 1;
            } else if (y >= 72 && y <= 77 && distance <= 7) {
                color = y == 72 ? 5 : 2;
            }
            if (y >= 15 && y <= 19 && distance <= 6) color = distance >= 5 ? 1 : 4;
            pixels[y * 29 + x] = color;
        }
    }
    return pixels;
}();

inline YorkReplacement yorkReplacement(int fid)
{
    const auto id = fid & 0xFFF;
    if (FID_TYPE(fid) == OBJ_TYPE_SCENERY && id == 262) {
        return yorkFrame<52, 81>(-5, 6, 10, york_tree_colors, york_tree_pixels);
    }
    if (FID_TYPE(fid) == OBJ_TYPE_SCENERY && id == 460) {
        return yorkFrame<91, 99>(-35, 21, 1, ::maine::original_scenery::colors, ::maine::original_scenery::sprite18);
    }
    if (FID_TYPE(fid) == OBJ_TYPE_SCENERY && id == 121) {
        return {{29, 79, 0, 5}, 10, yorkLampColors, yorkLampPixels.data(), std::size(yorkLampColors)};
    }
    if (FID_TYPE(fid) == OBJ_TYPE_TILE) {
        switch (id) {
        case 837: return yorkFrame<80, 36>(0, 0, 1, york_roof_0_colors, york_roof_0_pixels);
        case 838: return yorkFrame<80, 36>(0, 0, 1, york_roof_1_colors, york_roof_1_pixels);
        case 845: return yorkFrame<80, 36>(0, 0, 1, york_roof_2_colors, york_roof_2_pixels);
        }
    }
    if (FID_TYPE(fid) != OBJ_TYPE_WALL) return {};
    switch (id) {
    case 248: return yorkFrame<32, 125>(0, 12, 1, york_corner_colors, york_corner_pixels);
    case 393: return yorkFrame<57, 111>(12, 5, 1, york_jamb_left_colors, york_jamb_left_pixels);
    case 394: return yorkFrame<24, 102>(4, 2, 1, york_jamb_right_colors, york_jamb_right_pixels);
    case 395: return yorkFrame<32, 120>(0, 12, 1, york_wall_colors, york_wall_pixels);
    case 396: return yorkFrame<16, 120>(8, 12, 1, york_narrow_colors, york_narrow_pixels);
    default: return {};
    }
}

inline void writeYorkPixels(const YorkReplacement& replacement, unsigned char* pixels, int size, const unsigned char* palette)
{
    unsigned char mapped[256]{};
    for (std::size_t i = 1; i < replacement.colorCount; ++i) {
        const auto& color = replacement.colors[i];
        mapped[i] = palette[((color[0] >> 3) << 10) | ((color[1] >> 3) << 5) | (color[2] >> 3)];
    }
    for (int i = 0; i < size; ++i) {
        pixels[i] = mapped[replacement.pixels[i]];
    }
}

inline void writeYorkReplacement(const YorkReplacement& replacement, unsigned char* data, const unsigned char* palette)
{
    const auto& dimensions = replacement.dimensions;
    Art art{};
    art.field_0 = 4;
    art.framesPerSecond = replacement.fps;
    art.frameCount = 1;
    std::fill_n(art.xOffsets, 6, dimensions.x);
    std::fill_n(art.yOffsets, 6, dimensions.y);
    if (replacement.pixels == yorkLampPixels.data()) {
        std::fill_n(art.xOffsets + 1, 5, -178);
        std::fill_n(art.yOffsets + 1, 5, 32);
    }
    const ArtFrame frame{dimensions.width, dimensions.height, dimensions.width * dimensions.height, 0, 0};
    art.dataSize = sizeof(frame) + frame.size;
    std::memcpy(data, &art, sizeof(art));
    std::memcpy(data + sizeof(art), &frame, sizeof(frame));
    writeYorkPixels(replacement, data + sizeof(art) + sizeof(frame), frame.size, palette);
}

inline int yorkDoorArtSize()
{
    int size = sizeof(Art);
    for (const auto& frame : yorkDoorFrames) {
        size += sizeof(ArtFrame) + ((frame.dimensions.width * frame.dimensions.height + 3) & ~3);
    }
    return size;
}

inline void writeYorkDoorArt(unsigned char* data, const unsigned char* palette)
{
    Art art{};
    art.field_0 = 4;
    art.framesPerSecond = yorkDoorFrames[0].fps;
    art.frameCount = std::size(yorkDoorFrames);
    std::fill_n(art.xOffsets, 6, 7);
    std::fill_n(art.yOffsets, 6, 12);
    for (const auto& replacement : yorkDoorFrames) {
        art.dataSize += sizeof(ArtFrame) + replacement.dimensions.width * replacement.dimensions.height;
    }
    std::memcpy(data, &art, sizeof(art));
    auto* cursor = data + sizeof(Art);
    for (const auto& replacement : yorkDoorFrames) {
        const auto& dimensions = replacement.dimensions;
        const ArtFrame frame{dimensions.width, dimensions.height, dimensions.width * dimensions.height, dimensions.x, dimensions.y};
        std::memcpy(cursor, &frame, sizeof(frame));
        writeYorkPixels(replacement, cursor + sizeof(frame), frame.size, palette);
        cursor += sizeof(frame) + ((frame.size + 3) & ~3);
    }
}

} // namespace fallout::maine
