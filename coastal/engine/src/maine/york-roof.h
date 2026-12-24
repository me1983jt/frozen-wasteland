#pragma once

#include <algorithm>
#include <array>
#include <cstdlib>

namespace maine::york_roof {

inline bool storefront(int map, int elevation, int x, int y)
{
    return map == 181 && elevation == 0 && x >= 57 && x <= 67 && y >= 37 && y <= 44;
}

inline std::array<int, 3> color(int squareX, int squareY, int pixel)
{
    const int x = pixel % 80;
    const int y = pixel / 80;
    // Inverse of the roof projection, in 1/1536 of a map square.
    const int along = squareX * 1536 + 32 * y - 24 * (x - 48);
    const int across = squareY * 1536 + 48 * y + 12 * (x - 48);
    const int ridge = std::abs(across - 41 * 1536);
    const int eave = std::min(std::abs(across - 37 * 1536), std::abs(across - 45 * 1536));
    const int rib = along / 48 % 9;
    const int grain = (along / 24 * 13 + across / 24 * 7) % 11 - 5;
    const bool shaded = across > 41 * 1536;
    const int patch = ((along / 270 + across / 710) * 11 ^ (along / 920 - across / 390) * 17) & 31;
    const bool snow = ridge < 118 || (patch > 22 && rib > 1);
    if (snow) {
        const int light = (shaded ? 164 : 206) + grain;
        return {light - 5, light + 1, light + 13};
    }
    const int light = (shaded ? 78 : 111) + grain - (rib == 0 ? 27 : 0) - (eave < 180 ? 27 : 0);
    return {light + 28, light, light - 14};
}

}
