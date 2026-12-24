#pragma once

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <string_view>

namespace maine::york_storefront {

enum class Panel { None, Sign, Window, Siding, Shutter };

using Sign = std::array<std::string_view, 3>;

inline constexpr int streetWallArt = 395;
inline constexpr int inlandWallArt = 512;

struct Landmark {
    int map;
    int center;
    Sign sign;
    int art = streetWallArt;
};

inline constexpr int streetTrimArt = 396;
inline constexpr Landmark landmarks[] = {
    {181, 18120, {"YORK", "GENERAL", "STORE"}},
    {204, 18118, {"KITTERY", "SALVAGE", "YARD"}},
    {205, 18120, {"KITTERY", "TOWN", "MARKET"}},
    {206, 18120, {"COAST", "ROAD", "POST"}},
    {219, 18120, {"PORT", "DOCK", "OFFICE"}},
    {220, 18120, {"CONGRESS", "STREET", "MARKET"}},
    {221, 18122, {"WEST", "END", "SUPPLY"}},
    {222, 26894, {"EAST", "END", "DEPOT"}},
    {239, 18120, {"OGUNQUIT", "HARBOR", "SUPPLY"}},
    {293, 18122, {"BIDDEF.", "MILL", "OFFICE"}},
    {294, 18130, {"MILL", "WORKS", "SUPPLY"}},
    {336, 18120, {"WELLS", "ROAD", "MARKET"}},
    {346, 18122, {"ORCHARD", "BEACH", "GATE"}},
    {347, 26896, {"ORCHARD", "BEACH", "OUTPOST"}},
    {244, 18118, {"TOWN", "HALL", ""}, inlandWallArt},
    {249, 18118, {"MAIN", "ST", ""}, inlandWallArt},
    {250, 18120, {"WORK", "YARD", ""}, inlandWallArt},
    {251, 18130, {"COAL", "WOOD", ""}, inlandWallArt},
    {264, 18118, {"MAIN", "ST", ""}, inlandWallArt},
    {265, 33242, {"RIV.", "DOCK", ""}, inlandWallArt},
    {273, 18118, {"TOWN", "HALL", ""}, inlandWallArt},
    {274, 18130, {"MILL", "YARD", ""}, inlandWallArt},
    {275, 18120, {"MAIN", "ST", ""}, inlandWallArt},
    {276, 18130, {"WEST", "END", ""}, inlandWallArt},
    {341, 18118, {"GOVT", "HALL", ""}, inlandWallArt},
    {303, 18118, {"FORT", "POST", ""}, inlandWallArt},
    {304, 33242, {"N.", "ROAD", ""}, inlandWallArt},
    {305, 33256, {"PINE", "CAMP", ""}, inlandWallArt},
    {306, 25666, {"FARM", "ROAD", ""}, inlandWallArt},
    {319, 18118, {"COVE", "POST", ""}, inlandWallArt},
    {320, 25666, {"LAKE", "DOCK", ""}, inlandWallArt},
    {321, 33242, {"WEST", "ROAD", ""}, inlandWallArt},
    {322, 33256, {"LILY", "BAY", ""}, inlandWallArt},
};

inline const Landmark* landmarkFor(int map)
{
    for (const auto& landmark : landmarks) {
        if (landmark.map == map) return &landmark;
    }
    return nullptr;
}

inline Panel panelFor(const Landmark* landmark, int tile, int artNumber)
{
    if (!landmark) return Panel::None;
    const int offset = tile - landmark->center;
    const bool extended = landmark->map == 181 || landmark->map == 219 || landmark->map == 220;
    if (extended) {
        // Storefront wraps around the actual doorway. Leave the two jambs
        // and the intervening door opening in the native renderer.
        if (artNumber == streetTrimArt && offset % 2 != 0 && ((offset >= -3 && offset <= 3) || (offset >= 7 && offset <= 15))) {
            return Panel::Siding;
        }
        if (artNumber != streetWallArt) return Panel::None;
        if (offset == 0) return Panel::Sign;
        if (offset == -4 || offset == 12) return Panel::Window;
        if (offset == -2 || offset == 2 || offset == 8 || offset == 10 || offset == 14) {
            return landmark->map == 219 ? Panel::Shutter : Panel::Siding;
        }
        return Panel::None;
    }
    if (artNumber != landmark->art) return Panel::None;
    if (offset == 0) return Panel::Sign;
    if (offset == -2 || offset == 2) return Panel::Window;
    return Panel::None;
}

inline std::array<int, 5> glyph(char c)
{
    switch (c) {
    case 'A': return {2, 5, 7, 5, 5};
    case 'E': return {7, 4, 6, 4, 7};
    case 'G': return {7, 4, 5, 5, 7};
    case 'K': return {5, 5, 6, 5, 5};
    case 'L': return {4, 4, 4, 4, 7};
    case 'N': return {5, 7, 7, 7, 5};
    case 'O': return {7, 5, 5, 5, 7};
    case 'R': return {6, 5, 6, 5, 5};
    case 'S': return {7, 4, 7, 1, 7};
    case 'T': return {7, 2, 2, 2, 2};
    case 'Y': return {5, 5, 2, 2, 2};
    case 'B': return {6, 5, 6, 5, 6};
    case 'C': return {7, 4, 4, 4, 7};
    case 'D': return {6, 5, 5, 5, 6};
    case 'F': return {7, 4, 6, 4, 4};
    case 'H': return {5, 5, 7, 5, 5};
    case 'I': return {7, 2, 2, 2, 7};
    case 'M': return {5, 7, 7, 5, 5};
    case 'P': return {6, 5, 6, 4, 4};
    case 'Q': return {7, 5, 5, 7, 1};
    case 'U': return {5, 5, 5, 5, 7};
    case 'V': return {5, 5, 5, 5, 2};
    case 'W': return {5, 5, 7, 7, 5};
    case '.': return {0, 0, 0, 0, 2};
    default: return {};
    }
}

// The larger Portland facade treatment borrows the weathered timber, frosted
// corrugation and warm light from the York building reference.
template <typename Put, typename Color>
inline void paintStreetFront(Panel panel, int map, int width, Put put, Color color, int phase)
{
    const bool dock = map == 219;
    const bool york = map == 181;
    for (int y = 19; y < 108; ++y) {
        for (int x = 0; x < width; ++x) {
            unsigned grain = static_cast<unsigned>(x + 13) * 0x9e3779b9u
                ^ static_cast<unsigned>(y + 5) * 0x85ebca6bu;
            grain ^= grain >> 15;
            const int wear = static_cast<int>(grain & 3u);
            const int joint = dock ? (x % 7) : (y % 6);
            if (y >= 98) {
                const int mortar = y % 5 == 0 || (x + (y / 5 % 2) * 4) % 9 == 0;
                const bool frost = y >= 103 && (grain & 7u) >= 3u;
                put(x, y, frost ? color(22 + wear, 23 + wear, 24 + wear)
                    : mortar ? color(8, 8, 8) : color(12 + wear, 11 + wear, 10 + wear));
            } else if (joint == 0) {
                put(x, y, dock ? color(8, 5, 4) : color(7, 8, 5));
            } else if (joint == 1 || (grain & 15u) == 8u) {
                put(x, y, color(15 + wear, 12 + wear, 8 + wear));
            } else {
                put(x, y, dock ? color(12 + wear, 7 + wear, 5 + wear)
                    : color(7 + wear, 10 + wear, 6 + wear));
            }
        }
    }

    if (panel == Panel::Siding && !york) return;
    if (panel == Panel::Shutter) {
        for (int y = 48; y <= 96; ++y) {
            for (int x = 1; x < 31; ++x) {
                const bool trim = x < 3 || x >= 29 || y == 48;
                const bool rail = y % 12 == 0 || y % 12 == 1;
                const int wear = (x * 11 + y * 7) % 4;
                put(x, y, trim ? color(16 + wear, 11 + wear, 7 + wear)
                    : rail ? color(20, 16, 11)
                    : color(7 + wear, 7 + wear, 7 + wear));
            }
        }
        return;
    }

    const bool sign = panel == Panel::Sign;
    const int top = sign ? (york ? 27 : 34) : (york ? 80 : 59);
    const int bottom = sign ? (york ? 65 : 73) : 94;
    for (int y = top; panel != Panel::Siding && y <= bottom; ++y) {
        for (int x = 0; x < 32; ++x) {
            const int grain = (x * 19 + y * 17) % 5;
            auto shade = color(10 + grain, 6 + grain, 4 + grain);
            if (x < 2 || x > 29 || y < top + 2 || y >= bottom - 2) {
                shade = color(16 + grain, 12 + grain, 8 + grain);
                if (y == bottom && grain < 4) shade = color(24, 25, 27);
            } else if (!sign && x != 10 && x != 21 && y != 72 && y != 82) {
                const int glow = std::max(0, 12 - std::abs(x - 18) / 2 - std::abs(y - 82) / 2);
                shade = color(13 + glow + grain, 6 + glow / 2 + grain, 2 + grain);
            }
            put(x, y, shade);
        }
    }

    if (dock) return;
    const int canopy = york ? 65 : sign ? 76 : 48;
    const int lip = canopy + (york ? 10 : 7);
    if (york) {
        for (int y = lip + 1; y <= lip + 4; ++y) {
            for (int x = 0; x < width; ++x) {
                const int fade = y - lip;
                put(x, y, color(4 + fade, 5 + fade, 3 + fade));
            }
        }
    }
    for (int y = canopy; y <= lip; ++y) {
        for (int x = 0; x < width; ++x) {
            const unsigned across = static_cast<unsigned>(x + phase + 1020);
            const int rib = (across + (y - canopy) / 2) % 5;
            const bool snow = y < canopy + 2 + static_cast<int>((across * 7 + across / 3) % 4);
            put(x, y, y >= lip - (york ? 1 : 0) ? color(10, 7, 5)
                : snow ? color(22 + rib, 23 + rib, 24 + rib)
                : color(15 + rib, 8 + rib, 5 + rib));
        }
    }
}

// The front wall rises one screen pixel per four pixels to the right.
struct Alignment {
    bool active = false;
    int xFromRight = 0;
    int yFromTop = 0;
};
inline int facadeRow(int x, int y, int width, Alignment alignment)
{
    if (!alignment.active) return y + (width - 1 - x) / 4;
    const int offset = alignment.xFromRight - x;
    const int slope = offset >= 0 ? offset / 4 : (offset - 3) / 4;
    return y + alignment.yFromTop + slope;
}

inline bool paint(Panel type, unsigned char* pixels, int width, int height,
    const unsigned char* colorTable, const Sign& lines, int map = -1, std::uint8_t* rgba = nullptr, Alignment alignment = {})
{
    const bool extended = map == 181 || map == 219 || map == 220;
    const bool narrow = width == 16 && ((extended && type == Panel::Siding && height == 120) || height == 106);
    if (type == Panel::None || !pixels || !colorTable || (!narrow && (width != 32 || height != 120))) return false;
    struct Color { unsigned char index; int r, g, b; };
    const auto color = [&](int r, int g, int b) {
        return Color{colorTable[(r << 10) | (g << 5) | b], r, g, b};
    };
    const auto put = [&](int x, int y, Color shade) {
        const int row = facadeRow(x, y, width, alignment);
        if (row < 0 || row >= height) return;
        auto& pixel = pixels[row * width + x];
        if (pixel == 0 || pixel >= 229) return;
        if (shade.index > 0 && shade.index < 229) pixel = shade.index;
        if (!rgba) return;
        for (int dy = 0; dy < 4; ++dy) {
            for (int dx = 0; dx < 4; ++dx) {
                const int variation = ((x * 13 + row * 7 + dx * 5 + dy * 3) & 7) - 3;
                auto* subpixel = rgba + ((row * 4 + dy) * width * 4 + x * 4 + dx) * 4;
                subpixel[0] = static_cast<std::uint8_t>(std::clamp(shade.r * 255 / 31 + variation, 0, 255));
                subpixel[1] = static_cast<std::uint8_t>(std::clamp(shade.g * 255 / 31 + variation, 0, 255));
                subpixel[2] = static_cast<std::uint8_t>(std::clamp(shade.b * 255 / 31 + variation, 0, 255));
                subpixel[3] = 255;
            }
        }
    };
    if (extended) {
        paintStreetFront(type, map, width, put, color, alignment.active ? -alignment.xFromRight : 0);
    } else {
        for (int y = 34; y < 74; ++y) {
            for (int x = 1; x < width - 1; ++x) {
                const bool frame = x < 3 || x > width - 4 || y < 37 || y > 71;
                const unsigned grain = (static_cast<unsigned>(x) * 137u + static_cast<unsigned>(y) * 197u) % 4;
                Color shade;
                if (y == 34 || (y == 73 && grain < 3)) shade = color(24, 25, 25);
                else if (frame) shade = color(13 + grain, 9 + grain, 5 + grain);
                else if (type == Panel::Sign) shade = color(8 + grain, 5 + grain, 3);
                else if (x == width / 2 - 1 || x == width / 2 || y == 52 || y == 53) shade = color(9, 6, 4);
                else shade = color(30, 11 + (y - 37) / 3 + grain, 3 + grain);
                put(x, y, shade);
            }
        }
    }
    if (type == Panel::Sign) {
        for (int row = 0; row < static_cast<int>(lines.size()); ++row) {
            if (lines[row].size() > static_cast<std::size_t>(width / 4)) continue;
            int x = (width - static_cast<int>(lines[row].size()) * 4 + 1) / 2;
            for (char letter : lines[row]) {
                const auto pixels = glyph(letter);
                for (int y = 0; y < 5; ++y) {
                    for (int col = 0; col < 3; ++col) {
                        if (pixels[y] & (4 >> col)) put(x + col, (map == 181 ? 32 : 40) + row * 10 + y, color(30, 27, 18));
                    }
                }
                x += 4;
            }
        }
    }
    return true;
}

}
