#include "maine/fallback-font.h"
#include "maine/fallback-palette.h"

#include <cassert>

int main()
{
    using namespace fallout::maine;
    const auto palette = makeFallbackPalette();
    for (int index : palette.lookup) {
        assert(index > 0 && index < FallbackPalette::colorLimit);
    }
    assert(palette.colors[3 * palette.lookup[0]] == 0);
    for (int channel = 0; channel < 3; ++channel) {
        assert(palette.colors[3 * palette.lookup[32767] + channel] == 63);
    }

    for (const auto& glyph : fallbackGlyphs) {
        assert(glyph.width <= 16);
        for (auto row : glyph.rows) {
            assert((row >> glyph.width) == 0);
        }
    }
    for (int code = '!'; code <= '~'; ++code) {
        bool visible = false;
        for (auto row : fallbackGlyphs[code].rows) {
            visible |= row != 0;
        }
        assert(visible);
    }
}
