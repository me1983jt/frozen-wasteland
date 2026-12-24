#include "maine/hd-character.h"

#include <cassert>

int main()
{
    assert(maine::hd_character::enabled());
    maine::hd_character::Overlay overlay;
    const std::array<uint8_t, 6> indexed{10, 20, 30, 40, 50, 60};
    const std::array<uint8_t, 6> coverage{4, 0, 229, 4, 4, 4};
    const std::array<int, 6> light{65536, 65536, 65536, 32768, 0, 65536};
    const auto color = [](int, uint8_t) { return std::array<int, 3>{240, 140, 50}; };

    overlay.begin(indexed.data(), 3, 2);
    overlay.putTerrain({0, 0, 2, 1}, 0, 0, 3, coverage.data(), 65536, color, light.data(), 3);
    assert(overlay.cells.empty());
    assert(overlay.terrain[0].expected == 10 && overlay.terrain[0].rgba[0] == 240);
    assert(overlay.terrain[1].rgba[3] == 0 && overlay.terrain[2].rgba[3] == 0);
    assert(overlay.terrain[3].rgba[0] == 120 && overlay.terrain[3].rgba[1] == 70);
    assert(overlay.terrain[4].rgba[0] == 0 && overlay.terrain[4].rgba[3] == 255);
    const uint8_t wallMask[] = {255, 0};
    overlay.erase({0, 1, 1, 1}, wallMask, 2);
    assert(overlay.terrain[3].rgba[3] == 0 && overlay.terrain[4].rgba[3] == 255);
    overlay.erase({0, 0, 2, 1});
    assert(overlay.terrain[0].rgba[3] == 0 && overlay.terrain[5].rgba[3] == 0);
    std::array<uint8_t, 768> palette{};
    palette[4 * 3] = 63;
    palette[4 * 3 + 1] = 32;
    overlay.putIndexedArt({0, 0, 2, 1}, 0, 0, 3, coverage.data(), 32768, palette.data());
    assert(overlay.terrain[0].rgba[0] == 127 && overlay.terrain[0].rgba[1] == 64);
    assert(overlay.terrain[0].expected == indexed[0]);
    assert(overlay.terrain[1].rgba[3] == 0 && overlay.terrain[2].rgba[3] == 0);
    overlay.reset();
    assert(overlay.terrain.empty());
}
