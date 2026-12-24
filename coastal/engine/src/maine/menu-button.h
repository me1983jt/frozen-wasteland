#pragma once

#include <vector>

#include "color.h"
#include "game_sound.h"
#include "maine/material-ui.h"
#include "maine/painted-button.h"
#include "text_font.h"
#include "window_manager.h"

namespace fallout {
struct MaineMenuButtonArt {
    std::vector<unsigned char> normal;
    std::vector<unsigned char> pressed;
    std::vector<unsigned char> disabled;
};

// Keep art alive for the lifetime of the window.
inline int maineMenuButton(int window, ::maine::material_ui::Rect rect,
    const char* label, int event, MaineMenuButtonArt& art, bool activateOnPress = false, int flags = 0)
{
    if (label == nullptr || rect.w < 12 || rect.h < 2 || rect.x < 0 || rect.y < 0
        || rect.w > windowGetWidth(window) - rect.x || rect.h > windowGetHeight(window) - rect.y) {
        return -1;
    }
    const auto rgb = [](int r, int g, int b) { return _colorTable[(r << 10) | (g << 5) | b]; };
    const ::maine::material_ui::Colors metal{
        rgb(4, 3, 2), rgb(8, 6, 4), rgb(12, 9, 6), rgb(5, 4, 3),
        rgb(12, 7, 4), rgb(17, 10, 5), 0, 0, 0, rgb(18, 15, 10)
    };
    const int oldFont = fontGetCurrent();
    fontSetCurrent(103);
    const int tx = std::max(5, (rect.w - fontGetStringWidth(label)) / 2);
    const int ty = (rect.h - fontGetLineHeight()) / 2;
    ::maine::hd_ui::ButtonArtwork fullColor;
    fullColor.owner = window;
    fullColor.x = rect.x;
    fullColor.y = rect.y;
    fullColor.width = rect.w;
    fullColor.height = rect.h;
    auto stateIndex = 0;
    for (auto* state : {&art.normal, &art.pressed, &art.disabled}) {
        state->resize(rect.w * rect.h);
        ::maine::material_ui::texture(state->data(), rect.w, rect.w, rect.h,
            {0, 0, rect.w, rect.h}, metal, false, state == &art.pressed);
        const auto appearance = state == &art.pressed ? MaineButtonState::Pressed
            : state == &art.disabled ? MaineButtonState::Disabled : MaineButtonState::Normal;
        mainePaintButton(state->data(), rect.w, rect.h, appearance);
        const auto background = *state;
        if (ty >= 0) {
            const int offset = state == &art.pressed && ty + fontGetLineHeight() + 1 < rect.h ? 1 : 0;
            if (ty + offset + fontGetLineHeight() + 1 <= rect.h) {
                fontDrawText(state->data() + (ty + offset + 1) * rect.w + tx + 1, label,
                    rect.w - tx - 6, rect.w, rgb(4, 3, 2));
            }
            fontDrawText(state->data() + (ty + offset) * rect.w + tx, label,
                rect.w - tx - 5, rect.w, state == &art.disabled ? rgb(18, 17, 14) : rgb(30, 27, 21));
        }
        fullColor.states[stateIndex++] = maineButtonPixels(rect.w, rect.h, appearance, state->data(), background.data());
    }
    fontSetCurrent(oldFont);
    const int id = buttonCreate(window, rect.x, rect.y, rect.w, rect.h,
        -1, -1, activateOnPress ? event : -1, activateOnPress ? -1 : event, art.normal.data(), art.pressed.data(), nullptr, flags);
    if (id != -1) {
        _win_register_button_disable(id, art.disabled.data(), art.disabled.data(), art.disabled.data());
        buttonSetCallbacks(id, _gsound_med_butt_press, _gsound_med_butt_release);
        if (!fullColor.states[0].empty()) {
            ::maine::hd_ui::buttons.emplace(id, std::move(fullColor));
            ::maine::hd_ui::drawButton(id, windowGetWidth(window), windowGetHeight(window), 0);
        }
    }
    return id;
}
}
