#include "skilldex.h"

#include <algorithm>
#include <cstdio>
#include <vector>

#include "color.h"
#include "cycle.h"
#include "game.h"
#include "game_mouse.h"
#include "input.h"
#include "interface.h"
#include "kb.h"
#include "maine/menu-button.h"
#include "maine/true-color-ui.h"
#include "map.h"
#include "object.h"
#include "skill.h"
#include "svga.h"
#include "text_font.h"
#include "window_manager.h"

namespace fallout {

int skilldexOpen()
{
    ScopedGameMode mode(GameMode::kSkilldex);
    // Codes stay in the old order so the game's skill-use dispatcher does not shift.
    struct FieldSkill {
        int skill;
        int code;
    };
    constexpr FieldSkill fieldSkills[] = {
        { SKILL_SNEAK, SKILLDEX_RC_SNEAK },
        { SKILL_LOCKPICK, SKILLDEX_RC_LOCKPICK },
        { SKILL_STEAL, SKILLDEX_RC_STEAL },
        { SKILL_TRAPS, SKILLDEX_RC_TRAPS },
        { SKILL_FIRST_AID, SKILLDEX_RC_FIRST_AID },
        { SKILL_DOCTOR, SKILLDEX_RC_DOCTOR },
        { SKILL_SCIENCE, SKILLDEX_RC_SCIENCE },
        { SKILL_REPAIR, SKILLDEX_RC_REPAIR },
    };
    std::vector<FieldSkill> skills;
    for (const FieldSkill& entry : fieldSkills) {
        if (skillIsShown(entry.skill)) {
            skills.push_back(entry);
        }
    }
    constexpr int width = 414;
    constexpr int height = 282;
    constexpr int margin = 14;
    constexpr int gap = 8;
    constexpr int buttonWidth = (width - 2 * margin - gap) / 2;
    constexpr int buttonHeight = 43;
    const int x = (screenGetWidth() - width) / 2;
    const int y = screenGetHeight() - INTERFACE_BAR_HEIGHT - height - gap;
    if (x < 0 || y < 0) {
        return -1;
    }

    const auto rgb = [](int r, int g, int b) { return _colorTable[(r << 10) | (g << 5) | b]; };
    const int win = windowCreate(x, y, width, height, rgb(4, 3, 2),
        WINDOW_MODAL | WINDOW_MOVE_ON_TOP | WINDOW_HIDDEN);
    if (win == -1) {
        return -1;
    }
    auto* pixels = windowGetBuffer(win);
    if (pixels == nullptr) {
        windowDestroy(win);
        return -1;
    }

    const ::maine::material_ui::Colors steel{
        rgb(4, 3, 2), rgb(8, 6, 4), rgb(12, 9, 6), rgb(5, 4, 3),
        rgb(14, 8, 4), rgb(19, 12, 7), 0, 0, 0, rgb(20, 15, 10)
    };
    ::maine::material_ui::texture(pixels, width, width, height,
        {0, 0, width, height}, steel, false);
    // Reserve the button rectangles. The title is drawn after the backdrop.
    std::vector<uint8_t> mask(width * height, 1);
    auto protect = [&](int x, int y, int w, int h) {
        for (int j = y; j < y + h; ++j)
            std::fill_n(mask.data() + j * width + x, w, uint8_t(0));
    };
    for (int index = 0; index < static_cast<int>(skills.size()); ++index)
        protect(margin + (index % 2) * (buttonWidth + gap),
            42 + (index / 2) * (buttonHeight + gap), buttonWidth, buttonHeight);
    protect(margin, 242, width - 2 * margin, 32);
    if (!::maine::true_color_ui::loadArtwork(win, width, height, 0, 0, width, height,
            pixels, width, "maine/art/ui/field-skills.rgba", mask.data())) {
        ::maine::true_color_ui::panel(win, width, height, 0, 0, width, height,
            pixels, width, ::maine::true_color_ui::steel, false, mask.data());
    }
    const int oldFont = fontGetCurrent();
    fontSetCurrent(103);
    fontDrawText(pixels + 13 * width + margin, "FIELD SKILLS", width - 2 * margin,
        width, rgb(30, 27, 21));
    fontSetCurrent(oldFont);

    std::vector<MaineMenuButtonArt> buttons(skills.size() + 1);
    for (int index = 0; index < static_cast<int>(skills.size()); ++index) {
        const int skill = skills[index].skill;
        char label[64];
        snprintf(label, sizeof(label), "%s  %d%%", skillGetName(skill),
            std::clamp(skillGetValue(gDude, skill), 0, 999));
        const int buttonX = margin + (index % 2) * (buttonWidth + gap);
        const int buttonY = 42 + (index / 2) * (buttonHeight + gap);
        if (maineMenuButton(win, {buttonX, buttonY, buttonWidth, buttonHeight},
                label, 501 + index, buttons[index]) == -1) {
            windowDestroy(win);
            return -1;
        }
    }
    if (maineMenuButton(win, {margin, 242, width - 2 * margin, 32},
            "Close", 500, buttons.back()) == -1) {
        windowDestroy(win);
        return -1;
    }

    gameMouseObjectsHide();
    gameMouseSetCursor(MOUSE_CURSOR_ARROW);
    const bool isoWasEnabled = isoDisable();
    colorCycleDisable();
    windowShow(win);
    windowRefresh(win);

    int result = 0;
    while (true) {
        sharedFpsLimiter.mark();
        const int key = inputGetInput();
        if (key == KEY_ESCAPE || key == KEY_UPPERCASE_S || key == KEY_LOWERCASE_S
            || key == KEY_RETURN || key == 500 || _game_user_wants_to_quit != 0) {
            break;
        }
        if (key >= 501 && key < 501 + static_cast<int>(skills.size())) {
            result = skills[key - 501].code;
            break;
        }
        renderPresent();
        sharedFpsLimiter.throttle();
    }

    if (result != 0) {
        inputBlockForTocks(1000 / 9);
    }
    windowDestroy(win);
    if (isoWasEnabled) {
        isoEnable();
    }
    colorCycleEnable();
    gameMouseSetCursor(MOUSE_CURSOR_ARROW);
    return result;
}

} // namespace fallout
