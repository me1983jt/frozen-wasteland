#pragma once

#include <algorithm>
#include <array>
#include <cstdlib>

#include "game_mouse.h"

namespace fallout::maine {
constexpr int cursorSize = 19;
constexpr int cursorCenter = cursorSize / 2;

// Transparent, dark iron, oxidized bronze, ivory and warning red.
using CursorArt = std::array<unsigned char, cursorSize * cursorSize>;

inline CursorArt makeCursorArt(int cursor, unsigned frame)
{
    CursorArt pixels{};
    if (cursor == MOUSE_CURSOR_NONE) {
        return pixels;
    }

    constexpr int directions[][2]{
        {-1, -1}, {0, -1}, {1, -1}, {1, 0},
        {1, 1}, {0, 1}, {-1, 1}, {-1, 0},
    };
    const bool scrolling = cursor >= MOUSE_CURSOR_SCROLL_NW && cursor <= MOUSE_CURSOR_SCROLL_W_INVALID;
    const bool smallArrow = cursor == MOUSE_CURSOR_SMALL_ARROW_UP || cursor == MOUSE_CURSOR_SMALL_ARROW_DOWN;
    const bool blocked = cursor >= MOUSE_CURSOR_SCROLL_NW_INVALID && cursor <= MOUSE_CURSOR_SCROLL_W_INVALID;
    constexpr const char* pointer[]{
        "#...........",
        "#o..........",
        "#io.........",
        "#iio........",
        "#iiio.......",
        "#iiiio......",
        "#iiiiio.....",
        "#iiiiiio....",
        "#iiiiiiio...",
        "#iiii#####..",
        "#ii#io......",
        "#i##io......",
        "##..#io.....",
        "....#io.....",
        ".....#......",
    };
    for (int y = 0; y < cursorSize; ++y) {
        for (int x = 0; x < cursorSize; ++x) {
            const int dx = x - cursorCenter;
            const int dy = y - cursorCenter;
            const int ax = std::abs(dx);
            const int ay = std::abs(dy);
            unsigned char ink = 0;
            if (cursor == MOUSE_CURSOR_ARROW) {
                if (y >= 1 && y <= 15 && x >= 1 && x <= 12) {
                    const char shade = pointer[y - 1][x - 1];
                    ink = shade == '#' ? 1 : shade == 'o' ? 2 : shade == 'i' ? 3 : 0;
                }
            } else if (scrolling || smallArrow) {
                const int direction = scrolling ? (cursor - MOUSE_CURSOR_SCROLL_NW) % 8
                    : cursor == MOUSE_CURSOR_SMALL_ARROW_UP ? 1 : 5;
                const int vx = directions[direction][0];
                const int vy = directions[direction][1];
                const int forward = dx * vx + dy * vy;
                const int side = std::abs(dx * vy - dy * vx);
                const int size = smallArrow ? 4 : 7;
                const int edge = std::min(size - forward, forward + size);
                const int width = forward >= 0 ? size - forward : 2;
                if (edge >= 0 && side <= width) {
                    ink = edge == 0 || side == width ? 1 : blocked ? 4 : 3;
                }
            } else if (cursor >= MOUSE_CURSOR_WATCH) {
                const int radius = dx * dx + dy * dy;
                if (radius >= 32 && radius <= 65) {
                    ink = radius >= 55 ? 1 : 2;
                }
                const auto& direction = directions[frame % 8];
                if (radius < 30 && ((dx == 0 && dy <= 0)
                    || (dx * direction[1] == dy * direction[0] && dx * direction[0] + dy * direction[1] >= 0))) {
                    ink = 3;
                }
            } else if (cursor == MOUSE_CURSOR_DESTROY) {
                if (ax <= 6 && ay <= 6 && std::abs(ax - ay) <= 1) {
                    ink = ax == ay ? 4 : 1;
                }
            } else {
                const int span = ax > ay ? ax : ay;
                if ((ax <= 1 || ay <= 1) && span <= 8
                    && (span >= 4 || cursor == MOUSE_CURSOR_PLUS)) {
                    ink = ax == 0 || ay == 0 ? 3 : 1;
                }
                if (cursor == MOUSE_CURSOR_USE_CROSSHAIR && ax + ay == 3) {
                    ink = 2;
                }
            }
            pixels[y * cursorSize + x] = ink;
        }
    }
    return pixels;
}
} // namespace fallout::maine
