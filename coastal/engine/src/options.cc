#include "maine/menu-button.h"
#include "maine/material-ui.h"
#include "maine/hd-ui-art.h"
#include "options.h"
#include <cstring>
#include "maine/native.h"
#include "maine/york-playtest.h"
#include "map.h"
#include "combat.h"

#include "art.h"
#include "color.h"
#include "cycle.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "game_mouse.h"
#include "game_sound.h"
#include "graph_lib.h"
#include "input.h"
#include "kb.h"
#include "loadsave.h"
#include "memory.h"
#include "message.h"
#include "mouse.h"
#include "preferences.h"
#include "svga.h"
#include "text_font.h"
#include "tile.h"
#include "window_manager.h"

namespace fallout {


static int optionsWindowInit();
static int optionsWindowFree();
static void _ShadeScreen(bool a1);

// 0x6638FC
static bool gOptionsWindowGameMouseObjectsWasVisible;

// 0x663900
static int gOptionsWindow;

// 0x663908
static unsigned char* gOptionsWindowBuffer;

// 0x66398C
static int gOptionsWindowOldFont;

// 0x663994
static bool gOptionsWindowIsoWasEnabled;

static MaineMenuButtonArt gOptionsButtons[8];

// 0x48FC50
int showOptions()
{
    ScopedGameMode gm(GameMode::kOptions);

    if (optionsWindowInit() == -1) {
        debugPrint("\nOPTION MENU: Error loading option dialog data!\n");
        return -1;
    }

    bool openMaineLab = false;
    bool openWorldMap = false;
    int rc = -1;
    while (rc == -1) {
        sharedFpsLimiter.mark();

        int keyCode = inputGetInput();

        if (keyCode == KEY_ESCAPE || keyCode == 504 || _game_user_wants_to_quit != 0) {
            rc = 0;
        } else {
            switch (keyCode) {
            case 507:
                if (maine::york_playtest::canExit(mapGetCurrentMap(), isInCombat())) { openWorldMap = true; rc = 0; }
                break;
            case 506:
                toggleEnhancedDisplay();
                rc = 0;
                break;
            case 505:
            case KEY_F11:
                if (!isInCombat()) { openMaineLab = true; rc = 0; }
                break;
            case KEY_RETURN:
            case KEY_UPPERCASE_O:
            case KEY_LOWERCASE_O:
            case KEY_UPPERCASE_D:
            case KEY_LOWERCASE_D:
                soundPlayFile("ib1p1xx1");
                rc = 0;
                break;
            case KEY_UPPERCASE_S:
            case KEY_LOWERCASE_S:
            case 500:
                if (lsgSaveGame(LOAD_SAVE_MODE_NORMAL) == 1) {
                    rc = 1;
                }
                break;
            case KEY_UPPERCASE_L:
            case KEY_LOWERCASE_L:
            case 501:
                if (lsgLoadGame(LOAD_SAVE_MODE_NORMAL) == 1) {
                    rc = 1;
                }
                break;
            case KEY_UPPERCASE_P:
            case KEY_LOWERCASE_P:
                soundPlayFile("ib1p1xx1");
                // FALLTHROUGH
            case 502:
                // PREFERENCES
                doPreferences(false);
                break;
            case KEY_PLUS:
            case KEY_EQUAL:
                brightnessIncrease();
                break;
            case KEY_UNDERSCORE:
            case KEY_MINUS:
                brightnessDecrease();
                break;
            case KEY_F12:
                takeScreenshot();
                break;
            case KEY_UPPERCASE_E:
            case KEY_LOWERCASE_E:
            case KEY_CTRL_Q:
            case KEY_CTRL_X:
            case KEY_F10:
            case 503:
                showQuitConfirmationDialog();
                break;
            }
        }

        renderPresent();
        sharedFpsLimiter.throttle();
    }

    optionsWindowFree();
    if (openMaineLab) maineLiveCareers();
    if (openWorldMap && !_game_user_wants_to_quit && maine::york_playtest::canExit(mapGetCurrentMap(), isInCombat())) {
        MapTransition transition{-2, -1, -1, -1};
        mapSetTransition(&transition);
    }

    return rc;
}

// 0x48FE14
static int optionsWindowInit()
{
    gOptionsWindowOldFont = fontGetCurrent();

    const int width = screenGetWidth();
    const int height = screenGetHeight();
    gOptionsWindow = windowCreate(0, 0, width, height, _colorTable[0],
        WINDOW_MODAL | WINDOW_MOVE_ON_TOP);
    if (gOptionsWindow == -1) {
        return -1;
    }

    gOptionsWindowIsoWasEnabled = isoDisable();

    gOptionsWindowGameMouseObjectsWasVisible = gameMouseObjectsIsVisible();
    if (gOptionsWindowGameMouseObjectsWasVisible) {
        gameMouseObjectsHide();
    }

    gameMouseSetCursor(MOUSE_CURSOR_ARROW);

    gOptionsWindowBuffer = windowGetBuffer(gOptionsWindow);
    mainePaintWindow(gOptionsWindowBuffer, width, height);
    maineWindowTrueColor(gOptionsWindow, gOptionsWindowBuffer, width, height);
    fontSetCurrent(103);
    const int panelWidth = std::min(width - 32, 640);
    const int gap = 12;
    const int buttonWidth = (panelWidth - gap) / 2;
    const int buttonHeight = std::min(64, (height - 40 - 3 * gap) / 4);
    const int x = (width - panelWidth) / 2;
    const int y = (height - 4 * buttonHeight - 3 * gap) / 2;
    const auto add = [&](int i, const char* label) {
        maineMenuButton(gOptionsWindow, {x + (i % 2) * (buttonWidth + gap),
            y + (i / 2) * (buttonHeight + gap), buttonWidth, buttonHeight},
            label, 500 + i, gOptionsButtons[i]);
    };
    constexpr const char* actions[] = {"Save game", "Load game", "Preferences", "Quit", "Resume journey"};
    for (int i = 0; i < 5; ++i) {
        add(i, actions[i]);
    }
    if (!isInCombat()) {
        add(5, "Maine Careers");
        add(6, "Toggle 2x Graphics");
        if (maine::york_playtest::canExit(mapGetCurrentMap(), false)) add(7, "World Map");
    }

    windowRefresh(gOptionsWindow);

    return 0;
}

// 0x490244
static int optionsWindowFree()
{
    windowDestroy(gOptionsWindow);
    fontSetCurrent(gOptionsWindowOldFont);

    if (gOptionsWindowGameMouseObjectsWasVisible) {
        gameMouseObjectsShow();
    }

    if (gOptionsWindowIsoWasEnabled) {
        isoEnable();
    }

    return 0;
}

// 0x4902B0
int showPause(bool a1)
{
    bool gameMouseWasVisible;
    if (!a1) {
        gOptionsWindowIsoWasEnabled = isoDisable();
        colorCycleDisable();

        gameMouseWasVisible = gameMouseObjectsIsVisible();
        if (gameMouseWasVisible) {
            gameMouseObjectsHide();
        }
    }

    gameMouseSetCursor(MOUSE_CURSOR_ARROW);
    _ShadeScreen(a1);

    constexpr int width = 360;
    constexpr int height = 152;
    const int window = windowCreate((screenGetWidth() - width) / 2,
        (screenGetHeight() - height) / 2, width, height, 256, WINDOW_MODAL | WINDOW_MOVE_ON_TOP);
    const int oldFont = fontGetCurrent();
    MaineMenuButtonArt resumeArt;
    if (window != -1) {
        auto* pixels = windowGetBuffer(window);
        bufferFill(pixels, width, height, width, _colorTable[5283]);
        mainePaintWindow(pixels, width, height, true);
        maineWindowTrueColor(window, pixels, width, height, true);
        fontSetCurrent(104);
        windowDrawText(window, "Journey paused", width - 48, 24, 22,
            _colorTable[(30 << 10) | (27 << 5) | 21] | 0x2000000);
        maineMenuButton(window, {24, 81, width - 48, 48}, "Resume journey", 504, resumeArt);
    }

    if (window != -1) windowRefresh(window);

    bool done = window == -1;
    while (!done) {
        sharedFpsLimiter.mark();

        int keyCode = inputGetInput();
        switch (keyCode) {
        case KEY_PLUS:
        case KEY_EQUAL:
            brightnessIncrease();
            break;
        case KEY_MINUS:
        case KEY_UNDERSCORE:
            brightnessDecrease();
            break;
        default:
            if (keyCode != -1 && keyCode != -2) {
                done = true;
            }

            if (_game_user_wants_to_quit != 0) {
                done = true;
            }
        }

        renderPresent();
        sharedFpsLimiter.throttle();
    }

    if (!a1) {
        tileWindowRefresh();
    }

    if (window != -1) windowDestroy(window);

    if (!a1) {
        if (gameMouseWasVisible) {
            gameMouseObjectsShow();
        }

        if (gOptionsWindowIsoWasEnabled) {
            isoEnable();
        }

        colorCycleEnable();

        gameMouseSetCursor(MOUSE_CURSOR_ARROW);
    }

    fontSetCurrent(oldFont);

    return window == -1 ? -1 : 0;
}

// 0x490748
static void _ShadeScreen(bool a1)
{
    if (a1) {
        mouseHideCursor();
    } else {
        mouseHideCursor();
        tileWindowRefresh();

        int windowWidth = windowGetWidth(gIsoWindow);
        int windowHeight = windowGetHeight(gIsoWindow);
        unsigned char* windowBuffer = windowGetBuffer(gIsoWindow);
        grayscalePaletteApply(windowBuffer, windowWidth, windowHeight, windowWidth);

        windowRefresh(gIsoWindow);
    }

    mouseShowCursor();
}

// init_options_menu
// 0x4928B8
int _init_options_menu()
{
    preferencesInit();

    grayscalePaletteUpdate(0, 255);

    return 0;
}

} // namespace fallout
