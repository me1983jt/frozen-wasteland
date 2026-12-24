#include "maine/york-storefront.h"
#include "maine/york-roof.h"

#include <array>
#include <cassert>
#include <set>

int main()
{
    using namespace maine::york_storefront;
    std::array<unsigned char, 32768> palette{};
    for (std::size_t i = 0; i < palette.size(); ++i) {
        palette[i] = static_cast<unsigned char>(2 + i % 226);
    }

    // Wide and narrow frames share the same screen-space height at a joint.
    assert(100 + facadeRow(30, 66, 32, {true, 31, 0})
        == 96 + facadeRow(14, 66, 16, {true, 15, 4}));
    assert(facadeRow(2, 66, 16, {true, 0, 0}) == 65);

    using namespace maine::york_roof;
    assert(storefront(181, 0, 57, 37));
    assert(!storefront(181, 1, 57, 37));
    assert(!storefront(219, 0, 57, 37));
    assert(!storefront(181, 0, 56, 37));
    // Matching pixels in overlapping projected tile bounds use the same paint.
    assert(color(60, 40, 12 * 80 + 48) == color(59, 40, 24 * 80));
    assert(color(60, 40, 0) != color(60, 43, 0));

    std::set<int> maps;
    for (const auto& landmark : landmarks) {
        assert(maps.insert(landmark.map).second);
        const auto* entry = landmarkFor(landmark.map);
        const bool extended = landmark.map == 181 || landmark.map == 219 || landmark.map == 220;
        assert(panelFor(entry, landmark.center, landmark.art) == Panel::Sign);
        assert(panelFor(entry, landmark.center + (extended ? -4 : -2), landmark.art) == Panel::Window);
        assert(panelFor(entry, landmark.center + (extended ? 12 : 2), landmark.art) == Panel::Window);
        assert(panelFor(entry, landmark.center, streetTrimArt) == Panel::None);
        if (extended) {
            const auto middle = landmark.map == 219 ? Panel::Shutter : Panel::Siding;
            assert(panelFor(entry, landmark.center + 2, streetWallArt) == middle);
            assert(panelFor(entry, landmark.center - 3, streetTrimArt) == Panel::Siding);
            assert(panelFor(entry, landmark.center + 5, streetTrimArt) == Panel::None);
        }

        for (const auto line : landmark.sign) {
            assert(line.size() <= (landmark.art == inlandWallArt ? 4 : 8));
            for (const char letter : line) {
                const auto shape = glyph(letter);
                assert(std::any_of(shape.begin(), shape.end(), [](int row) { return row != 0; }));
            }
        }
    }
    assert(maps.size() == 33);
    assert(landmarkFor(0) == nullptr);

    std::array<unsigned char, 32 * 120> wall;
    wall.fill(1);
    wall[40 * 32 + 24] = 0;
    wall[40 * 32 + 25] = 229;
    auto sign = wall;
    auto window = wall;
    assert(paint(Panel::Sign, sign.data(), 32, 120, palette.data(), landmarks[1].sign));
    assert(paint(Panel::Window, window.data(), 32, 120, palette.data(), landmarks[1].sign));
    assert(sign != wall && window != wall && sign != window);
    auto dock = wall;
    auto market = wall;
    auto shutter = wall;
    assert(paint(Panel::Window, dock.data(), 32, 120, palette.data(), landmarkFor(219)->sign, 219));
    assert(paint(Panel::Window, market.data(), 32, 120, palette.data(), landmarkFor(220)->sign, 220));
    assert(paint(Panel::Shutter, shutter.data(), 32, 120, palette.data(), landmarkFor(219)->sign, 219));
    assert(dock != market && dock != window && market != window && shutter != dock);
    std::array<unsigned char, 16 * 120> narrowWall;
    narrowWall.fill(1);
    const auto bareWall = narrowWall;
    assert(paint(Panel::Siding, narrowWall.data(), 16, 120, palette.data(), landmarkFor(220)->sign, 220));
    assert(narrowWall != bareWall);
    assert(!paint(Panel::Sign, narrowWall.data(), 16, 120, palette.data(), landmarkFor(220)->sign, 220));
    auto fullColorWall = wall;
    std::array<std::uint8_t, 32 * 120 * 64> rgba{};
    assert(paint(Panel::Window, fullColorWall.data(), 32, 120, palette.data(),
        landmarkFor(220)->sign, 220, rgba.data()));
    assert(fullColorWall == market);
    const auto subpixel = [&](int x, int y, int dx, int dy) {
        return &rgba[((y * 4 + dy) * 32 * 4 + x * 4 + dx) * 4];
    };
    assert(subpixel(24, 40, 0, 0)[3] == 0);
    assert(subpixel(25, 40, 0, 0)[3] == 0);
    assert(subpixel(12, 77, 0, 0)[3] == 255);
    assert(subpixel(12, 77, 0, 0)[0] != subpixel(12, 77, 1, 0)[0]);
    for (const auto& texture : {sign, window, dock, market, shutter}) {
        assert(texture[40 * 32 + 24] == 0);
        assert(texture[40 * 32 + 25] == 229);
    }
}
