#include "maine/material-ui.h"
#include "maine/true-color-ui.h"
#include "maine/painted-button.h"
#include "mainmenu.h"

#include <algorithm>
#include <array>
#include <ctype.h>
#include <vector>

#include "art.h"
#include "color.h"
#include "draw.h"
#include "game.h"
#include "game_sound.h"
#include "input.h"
#include "kb.h"
#include "mouse.h"
#include "palette.h"
#include "preferences.h"
#include "sfall_config.h"
#include "svga.h"
#include "text_font.h"
#include "version.h"
#include "window_manager.h"

namespace fallout {

#define MAIN_MENU_WINDOW_WIDTH 640
#define MAIN_MENU_WINDOW_HEIGHT 480

typedef enum MainMenuButton {
    MAIN_MENU_BUTTON_INTRO,
    MAIN_MENU_BUTTON_NEW_GAME,
    MAIN_MENU_BUTTON_LOAD_GAME,
    MAIN_MENU_BUTTON_OPTIONS,
    MAIN_MENU_BUTTON_CREDITS,
    MAIN_MENU_BUTTON_EXIT,
    MAIN_MENU_BUTTON_COUNT,
} MainMenuButton;

static int main_menu_fatal_error();
static void main_menu_play_sound(const char* fileName);

// 0x5194F0
static int gMainMenuWindow = -1;

// 0x5194F4
static unsigned char* gMainMenuWindowBuffer = nullptr;

// 0x519504
static bool _in_main_menu = false;

// 0x519508
static bool gMainMenuWindowInitialized = false;

// 0x51950C
static unsigned int gMainMenuScreensaverDelay = 120000;

// 0x519510
static const int gMainMenuButtonKeyBindings[MAIN_MENU_BUTTON_COUNT] = {
    KEY_LOWERCASE_I, // intro
    KEY_LOWERCASE_N, // new game
    KEY_LOWERCASE_L, // load game
    KEY_LOWERCASE_O, // options
    KEY_LOWERCASE_C, // credits
    KEY_LOWERCASE_E, // exit
};

// 0x519528
static const int _return_values[MAIN_MENU_BUTTON_COUNT] = {
    MAIN_MENU_INTRO,
    MAIN_MENU_NEW_GAME,
    MAIN_MENU_LOAD_GAME,
    MAIN_MENU_OPTIONS,
    MAIN_MENU_CREDITS,
    MAIN_MENU_EXIT,
};

// 0x614840
static int gMainMenuButtons[MAIN_MENU_BUTTON_COUNT];

// 0x614858
static bool gMainMenuWindowHidden;

// The button manager retains these buffers until the menu window closes.
static std::array<std::array<std::vector<unsigned char>, 2>, MAIN_MENU_BUTTON_COUNT> gMainMenuButtonPixels;

// 0x481650
int mainMenuWindowInit()
{
    if (gMainMenuWindowInitialized) {
        return 0;
    }

    colorPaletteLoad("color.pal");
    const int width = screenGetWidth();
    const int height = screenGetHeight();
    if (width < MAIN_MENU_WINDOW_WIDTH || height < MAIN_MENU_WINDOW_HEIGHT) {
        return -1;
    }
    gMainMenuWindow = windowCreate(0, 0, width, height, 0, WINDOW_HIDDEN | WINDOW_MOVE_ON_TOP);
    if (gMainMenuWindow == -1) {
        return -1;
    }
    gMainMenuWindowBuffer = windowGetBuffer(gMainMenuWindow);

    using ::maine::material_ui::texture;
    const auto rgb = [](int r, int g, int b) { return _colorTable[(r << 10) | (g << 5) | b]; };
    const ::maine::material_ui::Colors metal{
        rgb(4, 3, 2), rgb(8, 6, 4), rgb(12, 9, 6), rgb(5, 4, 3),
        rgb(12, 7, 4), rgb(17, 10, 5), 0, 0, 0, rgb(18, 15, 10)
    };
    texture(gMainMenuWindowBuffer, width, width, height, {0, 0, width, height}, metal, false);

    const int oldFont = fontGetCurrent();
    const auto drawCentered = [&](const char* text, int y, unsigned char color) {
        const int x = std::max(12, (width - fontGetStringWidth(text)) / 2);
        fontDrawText(gMainMenuWindowBuffer + y * width + x, text, width - x - 12, width, color);
    };
    const auto cream = rgb(30, 27, 21);
    static const auto yorkStore = [] {
        std::vector<uint8_t> art(384 * 264 * 4);
        if (!::maine::true_color_ui::readArtwork("maine/art/landmarks/york-store.rgba", art)) art.clear();
        return art;
    }();
    const bool showStore = !yorkStore.empty() && width <= 1024 && height <= 768;
    // Leave the left side to the York artwork and stack the actions at right.
    constexpr int gap = 7;
    constexpr int header = 76;
    constexpr int footer = 40;
    const int panelWidth = showStore ? std::min(340, width * 2 / 5) : std::min(width - 32, 420);
    const int panelX = showStore ? width - panelWidth - 24 : (width - panelWidth) / 2;
    const int buttonWidth = panelWidth;
    const int buttonHeight = std::clamp(
        (height - header - footer - (MAIN_MENU_BUTTON_COUNT - 1) * gap) / MAIN_MENU_BUTTON_COUNT,
        24, 64);
    const int stackHeight = MAIN_MENU_BUTTON_COUNT * buttonHeight + (MAIN_MENU_BUTTON_COUNT - 1) * gap;
    const int panelY = header + std::max(0, (height - header - footer - stackHeight) / 2);
    constexpr std::array menuRows{4, 0, 1, 2, 3, 5};
    const auto buttonY = [&](int index) { return panelY + menuRows[index] * (buttonHeight + gap); };
    const int storeWidth = std::min(512, panelX - 40);
    const int storeHeight = storeWidth * 132 / 192;
    const int storeX = (panelX - storeWidth) / 2;
    const int storeY = panelY + (stackHeight - storeHeight) / 2;
    // Keep artwork in the gaps between buttons. Text drawn afterward remains
    // visible through the compositor's native-pixel comparison.
    if (width <= 1024 && height <= 768) {
        std::vector<uint8_t> mask(size_t(width) * height, 1);
        for (int index = 0; index < MAIN_MENU_BUTTON_COUNT; ++index) {
            const int top = buttonY(index);
            for (int y = top; y < std::min(top + buttonHeight, height); ++y) {
                std::fill_n(mask.data() + size_t(y) * width + panelX, buttonWidth, uint8_t(0));
            }
        }
        if (!::maine::true_color_ui::loadArtwork(gMainMenuWindow, width, height,
                0, 0, width, height, gMainMenuWindowBuffer, width,
                "maine/art/ui/main-menu.rgba", mask.data(), 640, 480)) {
            ::maine::true_color_ui::panel(gMainMenuWindow, width, height,
                0, 0, width, height, gMainMenuWindowBuffer, width,
                ::maine::true_color_ui::wood, false, mask.data());
        }
    }
    if (showStore) {
        auto* background = gMainMenuWindowBuffer + storeY * width + storeX;
        mainePaintIndexedArtwork(background, storeWidth, storeHeight, width,
            yorkStore, 384, 264, 0, 0);
        ::maine::true_color_ui::loadArtwork(gMainMenuWindow, width, height,
            storeX, storeY, storeWidth, storeHeight, background, width,
            "maine/art/landmarks/york-store.rgba", nullptr, 192, 132);
    }
    fontSetCurrent(104);
    drawCentered("Maine Frozen Wasteland", 32, cream);
    fontSetCurrent(103);
    constexpr const char* labels[] = {"Opening film", "Begin Journey", "Resume Journey", "Settings", "Credits", "Exit"};
    for (int index = 0; index < MAIN_MENU_BUTTON_COUNT; ++index) {
        const char* text = labels[index];
        auto colors = metal;
        if (index == MAIN_MENU_BUTTON_NEW_GAME) {
            colors.olive = rgb(8, 9, 5);
            colors.oliveLight = rgb(12, 13, 8);
        }
        auto& art = gMainMenuButtonPixels[index];
        ::maine::hd_ui::ButtonArtwork faces;
        faces.owner = gMainMenuWindow;
        faces.x = panelX;
        faces.y = buttonY(index);
        faces.width = buttonWidth;
        faces.height = buttonHeight;
        for (int state = 0; state < 2; ++state) {
            art[state].resize(buttonWidth * buttonHeight);
            texture(art[state].data(), buttonWidth, buttonWidth, buttonHeight,
                {0, 0, buttonWidth, buttonHeight}, colors, false, state != 0);
            mainePaintButton(art[state].data(), buttonWidth, buttonHeight,
                state ? MaineButtonState::Pressed : MaineButtonState::Normal);
            const auto background = art[state];
            const int tx = std::max(8, (buttonWidth - fontGetStringWidth(text)) / 2);
            const int ty = (buttonHeight - fontGetLineHeight()) / 2;
            if (ty >= 0) {
                fontDrawText(art[state].data() + ty * buttonWidth + tx, text,
                    buttonWidth - tx - 8, buttonWidth, cream);
            }
            faces.states[state] = maineButtonPixels(buttonWidth, buttonHeight,
                static_cast<MaineButtonState>(state), art[state].data(), background.data());
        }
        gMainMenuButtons[index] = buttonCreate(gMainMenuWindow, panelX, buttonY(index),
            buttonWidth, buttonHeight, -1, -1, 1111, gMainMenuButtonKeyBindings[index],
            art[0].data(), art[1].data(), nullptr, 0);
        if (gMainMenuButtons[index] == -1) {
            fontSetCurrent(oldFont);
            return main_menu_fatal_error();
        }
        ::maine::hd_ui::buttons.insert_or_assign(gMainMenuButtons[index], std::move(faces));
    }

    fontSetCurrent(oldFont);
    gMainMenuWindowInitialized = true;
    gMainMenuWindowHidden = true;
    return 0;
}

// 0x481968
void mainMenuWindowFree()
{
    if (gMainMenuWindow != -1) {
        windowDestroy(gMainMenuWindow);
        gMainMenuWindow = -1;
    }
    gMainMenuWindowBuffer = nullptr;
    for (auto& art : gMainMenuButtonPixels) {
        for (auto& state : art) {
            state.clear();
        }
    }

    gMainMenuWindowInitialized = false;
}

// 0x481A00
void mainMenuWindowHide(bool animate)
{
    if (!gMainMenuWindowInitialized) {
        return;
    }

    if (gMainMenuWindowHidden) {
        return;
    }

    soundContinueAll();

    if (animate) {
        paletteFadeTo(gPaletteBlack);
        soundContinueAll();
    }

    windowHide(gMainMenuWindow);

    gMainMenuWindowHidden = true;
}

// 0x481A48
void mainMenuWindowUnhide(bool animate)
{
    if (!gMainMenuWindowInitialized) {
        return;
    }

    if (!gMainMenuWindowHidden) {
        return;
    }

    windowShow(gMainMenuWindow);

    if (animate) {
        colorPaletteLoad("color.pal");
        paletteFadeTo(_cmap);
    }

    gMainMenuWindowHidden = false;
}

// 0x481AA8
int _main_menu_is_enabled()
{
    return 1;
}

// 0x481AEC
int mainMenuWindowHandleEvents()
{
    _in_main_menu = true;

    bool oldCursorIsHidden = cursorIsHidden();
    if (oldCursorIsHidden) {
        mouseShowCursor();
    }

    unsigned int tick = getTicks();

    int rc = -1;
    while (rc == -1) {
        sharedFpsLimiter.mark();

        int keyCode = inputGetInput();

        for (int buttonIndex = 0; buttonIndex < MAIN_MENU_BUTTON_COUNT; buttonIndex++) {
            if (keyCode == gMainMenuButtonKeyBindings[buttonIndex] || keyCode == toupper(gMainMenuButtonKeyBindings[buttonIndex])) {
                // NOTE: Uninline.
                main_menu_play_sound("nmselec1");

                rc = _return_values[buttonIndex];

                if (buttonIndex == MAIN_MENU_BUTTON_CREDITS && (gPressedPhysicalKeys[SDL_SCANCODE_RSHIFT] != KEY_STATE_UP || gPressedPhysicalKeys[SDL_SCANCODE_LSHIFT] != KEY_STATE_UP)) {
                    rc = MAIN_MENU_QUOTES;
                }

                break;
            }
        }

        if (rc == -1) {
            if (keyCode == KEY_CTRL_R) {
                rc = MAIN_MENU_SELFRUN;
                continue;
            } else if (keyCode == KEY_PLUS || keyCode == KEY_EQUAL) {
                brightnessIncrease();
            } else if (keyCode == KEY_MINUS || keyCode == KEY_UNDERSCORE) {
                brightnessDecrease();
            } else if (keyCode == KEY_UPPERCASE_D || keyCode == KEY_LOWERCASE_D) {
                rc = MAIN_MENU_SCREENSAVER;
                continue;
            } else if (keyCode == 1111) {
                if (!(mouseGetEvent() & MOUSE_EVENT_LEFT_BUTTON_REPEAT)) {
                    // NOTE: Uninline.
                    main_menu_play_sound("nmselec0");
                }
                continue;
            }
        }

        if (keyCode == KEY_ESCAPE || _game_user_wants_to_quit == 3) {
            rc = MAIN_MENU_EXIT;

            // NOTE: Uninline.
            main_menu_play_sound("nmselec1");
            break;
        } else if (_game_user_wants_to_quit == 2) {
            _game_user_wants_to_quit = 0;
        } else {
            if (getTicksSince(tick) >= gMainMenuScreensaverDelay) {
                rc = MAIN_MENU_TIMEOUT;
            }
        }

        renderPresent();
        sharedFpsLimiter.throttle();
    }

    if (oldCursorIsHidden) {
        mouseHideCursor();
    }

    _in_main_menu = false;

    return rc;
}

// NOTE: Inlined.
//
// 0x481C88
static int main_menu_fatal_error()
{
    mainMenuWindowFree();

    return -1;
}

// NOTE: Inlined.
//
// 0x481C94
static void main_menu_play_sound(const char* fileName)
{
    soundPlayFile(fileName);
}

} // namespace fallout
