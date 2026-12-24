#pragma once

#include "maine/floor-library.h"

#include <cstdlib>

namespace maine::coastal_streets {

enum Material {
    Gravel = 2,
    PineLitter = 3,
    Paving = 5,
    Sand = 6,
    Planks = 7,
};

struct SurfaceArea {
    int left;
    int top;
    int right;
    int bottom;
    Material material;
};

// Square coordinates from the ground elevation of p1port and p2cong.
// Order matters where a surface meets the next one.
inline constexpr SurfaceArea oldPort[] = {
    {59, 45, 66, 51, Planks}, // Dock office apron.
    {66, 47, 79, 53, Planks}, // Loading platform along the warehouses.
    {53, 54, 59, 58, Planks}, // Fenced cargo sorting area.
    {55, 43, 80, 55, Gravel}, // Cargo hardstand behind the platform.
    {43, 64, 53, 70, Gravel}, // Service yard south of the road.
};

inline constexpr SurfaceArea congressStreet[] = {
    {54, 44, 77, 51, Paving}, // Continuous storefront promenade.
    {38, 48, 53, 52, Paving}, // Arrival plaza and market approach.
    {29, 61, 41, 66, Paving}, // Southern shop frontage.
    {43, 64, 54, 69, Paving}, // Pedestrian link to the south shops.
};

inline constexpr SurfaceArea y1vill[] = {
    {56, 45, 68, 48, Planks}, // General Store doorstep and loading apron.
    {48, 46, 59, 53, Paving}, // Approach from the arrival crossroads.
    {59, 48, 69, 51, Paving}, // Frontage path around the apron.
    {29, 62, 40, 67, Planks},
    {44, 65, 53, 72, Gravel},
};

inline constexpr SurfaceArea y2beach[] = {
    {56, 44, 70, 51, Planks},
    {42, 64, 56, 73, Sand},
    {30, 64, 41, 70, Sand},
};

inline constexpr SurfaceArea y3rtext[] = {
    {56, 44, 68, 50, Gravel},
    {39, 62, 54, 69, Gravel},
    {21, 33, 29, 40, PineLitter},
};

inline constexpr SurfaceArea y4cape[] = {
    {78, 44, 89, 50, Planks},
    {68, 45, 78, 50, Gravel},
    {43, 65, 55, 72, PineLitter},
};

inline constexpr SurfaceArea y5out[] = {
    {43, 66, 55, 75, Gravel},
    {28, 63, 41, 71, PineLitter},
    {75, 43, 87, 52, PineLitter},
};

inline constexpr SurfaceArea k1yard[] = {
    {56, 44, 77, 52, Gravel},
    {68, 52, 78, 58, Planks},
    {43, 65, 55, 73, Gravel},
};

inline constexpr SurfaceArea k2town[] = {
    {56, 44, 70, 51, Paving},
    {30, 63, 41, 70, Paving},
    {43, 66, 54, 71, Planks},
};

inline constexpr SurfaceArea k3rtext[] = {
    {55, 44, 68, 51, Gravel},
    {43, 65, 54, 72, Paving},
    {19, 80, 31, 86, Gravel},
};

inline constexpr SurfaceArea p3west[] = {
    {56, 44, 71, 50, Paving},
    {30, 63, 42, 69, Planks},
    {45, 65, 54, 74, Paving},
};

inline constexpr SurfaceArea p4east[] = {
    {56, 44, 71, 53, Gravel},
    {32, 63, 44, 69, Planks},
    {44, 66, 56, 71, Gravel},
};

inline constexpr SurfaceArea bid1[] = {
    {55, 50, 59, 53, Paving}, // Mill-office well apron.
    {55, 44, 70, 52, Gravel},
    {31, 63, 43, 71, Gravel},
    {43, 66, 55, 74, Planks},
};

inline constexpr SurfaceArea bid2[] = {
    {55, 44, 70, 52, Planks},
    {42, 65, 55, 73, Gravel},
    {19, 81, 29, 87, Gravel},
};

inline constexpr SurfaceArea wells1[] = {
    {55, 44, 71, 51, Paving},
    {30, 63, 43, 69, Planks},
    {42, 66, 55, 73, Gravel},
};

inline constexpr SurfaceArea og1[] = {
    {55, 44, 69, 52, Planks},
    {69, 46, 82, 52, Planks},
    {70, 52, 83, 58, Sand},
};

inline constexpr SurfaceArea oob1[] = {
    {16, 13, 60, 17, Planks},
    {16, 37, 60, 41, Planks},
    {16, 61, 60, 65, Planks},
    {16, 85, 60, 89, Planks},
    {55, 21, 62, 32, Sand},
};

inline constexpr SurfaceArea oob2[] = {
    {44, 77, 55, 88, Gravel},
    {38, 43, 60, 54, PineLitter},
    {42, 53, 56, 59, Planks},
};

inline constexpr SurfaceArea harmst[] = {
    {55, 44, 70, 50, Paving},
    {30, 63, 41, 70, Planks},
    {42, 66, 54, 71, Gravel},
};

inline constexpr SurfaceArea wa1dt[] = {
    {54, 44, 72, 51, Paving},
    {32, 63, 42, 69, Paving},
    {43, 66, 55, 72, Gravel},
};

inline constexpr SurfaceArea wa2ind[] = {
    {55, 44, 72, 52, Gravel},
    {43, 65, 56, 73, Gravel},
    {21, 81, 33, 86, Planks},
};

inline constexpr SurfaceArea wa3res[] = {
    {56, 44, 70, 48, Paving},
    {31, 63, 42, 69, Planks},
    {42, 66, 56, 74, PineLitter},
};

inline constexpr SurfaceArea sk1dt[] = {
    {55, 44, 68, 50, Paving},
    {29, 62, 41, 66, Planks},
    {43, 65, 55, 71, Paving},
};

inline constexpr SurfaceArea sk2riv[] = {
    {30, 62, 42, 68, Planks},
    {42, 65, 56, 72, Planks},
    {21, 80, 32, 87, Gravel},
};

inline constexpr SurfaceArea lew1[] = {
    {55, 44, 73, 51, Paving},
    {43, 66, 55, 73, Paving},
    {30, 62, 41, 68, Planks},
};

inline constexpr SurfaceArea lew2[] = {
    {54, 44, 71, 52, Gravel},
    {43, 66, 56, 74, Planks},
    {19, 81, 32, 87, Gravel},
};

inline constexpr SurfaceArea aub1[] = {
    {55, 44, 71, 50, Paving},
    {30, 63, 43, 71, Paving},
    {42, 66, 54, 72, Gravel},
};

inline constexpr SurfaceArea aub2[] = {
    {56, 44, 70, 49, Paving},
    {30, 63, 42, 68, Planks},
    {43, 66, 56, 75, PineLitter},
};

inline constexpr SurfaceArea aug1[] = {
    {55, 44, 72, 53, Paving},
    {46, 48, 54, 56, Paving},
    {31, 63, 44, 69, Paving},
};

inline constexpr SurfaceArea fk1[] = {
    {54, 44, 70, 51, Planks},
    {41, 65, 55, 74, Gravel},
    {30, 62, 43, 68, PineLitter},
};

inline constexpr SurfaceArea fk2[] = {
    {30, 62, 41, 68, Planks},
    {42, 65, 57, 72, PineLitter},
    {20, 81, 31, 87, Gravel},
};

inline constexpr SurfaceArea fk3[] = {
    {31, 62, 44, 71, PineLitter},
    {20, 81, 33, 88, Planks},
    {46, 60, 58, 66, Gravel},
};

inline constexpr SurfaceArea fk4[] = {
    {30, 62, 41, 68, Gravel},
    {42, 65, 56, 73, Planks},
    {21, 80, 33, 86, PineLitter},
};

inline constexpr SurfaceArea gvcross[] = {
    {55, 44, 70, 52, Gravel},
    {29, 62, 42, 68, Paving},
    {42, 65, 54, 71, Planks},
};

inline constexpr SurfaceArea gvlake[] = {
    {30, 62, 42, 70, Planks},
    {43, 65, 57, 73, Planks},
    {20, 81, 33, 86, Gravel},
};

inline constexpr SurfaceArea gvlily[] = {
    {30, 62, 42, 68, Planks},
    {43, 65, 55, 74, PineLitter},
    {23, 80, 33, 87, Gravel},
};

inline constexpr SurfaceArea gvwest[] = {
    {30, 62, 42, 70, Gravel},
    {43, 65, 56, 74, PineLitter},
    {21, 80, 33, 87, Planks},
};

struct District {
    std::string_view name;
    const SurfaceArea* areas;
    std::size_t count;
};

template <std::size_t N>
constexpr District district(std::string_view name, const SurfaceArea (&areas)[N])
{
    return {name, areas, N};
}

inline constexpr District districts[] = {
    district("y1vill", y1vill),
    district("y2beach", y2beach),
    district("y3rtext", y3rtext),
    district("y4cape", y4cape),
    district("y5out", y5out),
    district("k1yard", k1yard),
    district("k2town", k2town),
    district("k3rtext", k3rtext),
    district("p1port", oldPort),
    district("p2cong", congressStreet),
    district("p3west", p3west),
    district("p4east", p4east),
    district("bid1", bid1),
    district("bid2", bid2),
    district("wells1", wells1),
    district("og1", og1),
    district("oob1", oob1),
    district("oob2", oob2),
    district("harmst", harmst),
    district("wa1dt", wa1dt),
    district("wa2ind", wa2ind),
    district("wa3res", wa3res),
    district("sk1dt", sk1dt),
    district("sk2riv", sk2riv),
    district("lew1", lew1),
    district("lew2", lew2),
    district("aub1", aub1),
    district("aub2", aub2),
    district("aug1", aug1),
    district("fk1", fk1),
    district("fk2", fk2),
    district("fk3", fk3),
    district("fk4", fk4),
    district("gvcross", gvcross),
    district("gvlake", gvlake),
    district("gvlily", gvlily),
    district("gvwest", gvwest),
};

struct CropBed {
    std::string_view map;
    int left, top, right, bottom;
};

// Beds follow the planted rows in the Southern Coast map archive.
inline constexpr CropBed cropBeds[] = {
    {"y1vill", 49, 56, 52, 57},
    {"y3rtext", 53, 55, 56, 56},
    {"y4cape", 52, 55, 55, 56},
    {"y5out", 52, 56, 55, 57},
    {"k2town", 51, 55, 54, 56},
    {"k3rtext", 55, 55, 58, 56},
    {"p3west", 53, 55, 56, 56},
    {"p4east", 52, 55, 55, 56},
    {"bid1", 52, 55, 55, 56},
    {"bid2", 51, 55, 54, 56},
    {"wells1", 54, 55, 57, 56},
    {"og1", 55, 55, 58, 56},
    {"oob2", 56, 53, 59, 54},
};

inline bool isCropBed(std::string_view map, int elevation, bool indoor, int tile, int x, int y)
{
    if (elevation != 0 || indoor || tile != 2289) return false;
    if (map.size() >= 4 && map.substr(map.size() - 4) == ".map") map.remove_suffix(4);
    for (const auto& bed : cropBeds) {
        if (map == bed.map) return x >= bed.left && x <= bed.right && y >= bed.top && y <= bed.bottom;
    }
    return false;
}

inline int cropSoil(int along, int across, int base, unsigned seed)
{
    // Furrows run along each crop row and line up at the tile boundaries.
    const int row = (across + 1536) % 1536;
    const unsigned grain = floor_library::terrainHash(along / 37, across / 47, seed);
    const int shade = row >= 380 && row <= 1030 ? 3 : 0;
    const int dirt = ((11 + shade + (grain & 1)) << 10) | ((7 + shade) << 5) | (4 + shade);
    const int weight = 92 + std::min({row, 1536 - row, 260}) * 130 / 260;
    return floor_library::mixColor(base, dirt, weight);
}

// 1536 units per square in the same map projection as the floor renderer.
inline int yorkFrontage(int color, int material, int along, int across, int x, int y, unsigned seed)
{
    if (material == Planks && along >= 57 * 1536 && along < 68 * 1536) {
        const int distance = across - 45 * 1536;
        if (distance >= 0 && distance < 820) {
            const int weight = (820 - distance) * 108 / 820;
            return floor_library::mixColor(color, (7 << 10) | (6 << 5) | 5, weight);
        }
    }
    if ((material != 4 && material != Paving) || along < 55 * 1536 || along >= 70 * 1536
        || across < 49 * 1536 || across >= 51 * 1536) return color;

    const int drift = floor_library::yorkDrift(x, y, 39, seed ^ 0x3adfu);
    const int sway = (drift - 128) * 2;
    const int track = std::min(std::abs(across - (49 * 1536 + 800) - sway),
        std::abs(across - (50 * 1536 + 735) - sway));
    const int ends = std::min({along - 55 * 1536, 70 * 1536 - along, 1536});
    const int weight = std::max(0, 430 - track) * ends / (1536 * 4);
    return floor_library::mixColor(color, (7 << 10) | (7 << 5) | 7, weight);
}

inline floor_library::Blend applyAreas(const District& district,
    floor_library::Blend base, int tile, int x, int y, unsigned seed, unsigned square)
{
    for (std::size_t i = 0; i < district.count; ++i) {
        const auto& area = district.areas[i];
        const int distance = std::min({x - area.left, y - area.top, area.right - x, area.bottom - y});
        if (distance < 0) continue;

        const auto surface = floor_library::terrainBlend(area.material, tile, false, false, x, y, seed, 0, square);
        if (distance >= 2) return surface;
        return {base.first, surface.first, distance == 0 ? 96 : 192};
    }
    return base;
}

inline floor_library::Blend apply(floor_library::Blend base, std::string_view map,
    int elevation, bool indoor, int tile, int x, int y, unsigned seed, unsigned square)
{
    // The authored areas cover only the shared grass and asphalt placeholders.
    // Keep native markings, special tiles, and all surfaces under a roof.
    if (elevation != 0 || indoor || (tile != 18 && tile != 2289)) return base;
    if (map.size() >= 4 && map.substr(map.size() - 4) == ".map") map.remove_suffix(4);
    for (const auto& district : districts) {
        if (map == district.name) return applyAreas(district, base, tile, x, y, seed, square);
    }
    return base;
}

}
