#include "maine/cursor-art.h"
#include "maine/floor-library.h"

#include <algorithm>
#include <cassert>

int main()
{
    using namespace fallout;
    using namespace fallout::maine;
    for (int cursor = MOUSE_CURSOR_NONE; cursor < MOUSE_CURSOR_TYPE_COUNT; ++cursor) {
        for (unsigned frame = 0; frame < 8; ++frame) {
            const auto pixels = makeCursorArt(cursor, frame);
            assert(std::count(pixels.begin(), pixels.end(), 0) > 0);
            const auto brightest = *std::max_element(pixels.begin(), pixels.end());
            assert(cursor == MOUSE_CURSOR_NONE ? brightest == 0 : brightest > 0 && brightest <= 4);
        }
    }
    assert(makeCursorArt(MOUSE_CURSOR_ARROW, 0)[cursorSize + 1] != 0);
    assert(makeCursorArt(MOUSE_CURSOR_WAIT_WATCH, 0) != makeCursorArt(MOUSE_CURSOR_WAIT_WATCH, 1));

    // Adjacent ground tiles must meet exactly at integer screen pixels.
    const auto& mask = ::maine::floor_library::groundCoverage;
    assert(std::count(mask.begin(), mask.end(), 1) == 1536);
    for (int y = 0; y < 36; ++y) {
        for (int x = 0; x < 80; ++x) {
            int coverage = 0;
            for (int i = -2; i <= 2; ++i) {
                for (int j = -2; j <= 2; ++j) {
                    const int sx = x + 48 * i - 32 * j;
                    const int sy = y - 12 * i - 24 * j;
                    if (sx >= 0 && sx < 80 && sy >= 0 && sy < 36) {
                        coverage += mask[sy * 80 + sx];
                    }
                }
            }
            assert(coverage == 1);
        }
    }
}
