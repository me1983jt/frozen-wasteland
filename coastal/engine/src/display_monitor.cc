#include "display_monitor.h"

#include <string.h>
#include <algorithm>
#include <vector>

#include <fstream>

#include "art.h"
#include "color.h"
#include "combat.h"
#include "draw.h"
#include "game_mouse.h"
#include "game_sound.h"
#include "geometry.h"
#include "input.h"
#include "interface.h"
#include "maine/material-ui.h"
#include "maine/painted-button.h"
#include "maine/true-color-ui.h"
#include "memory.h"
#include "sfall_config.h"
#include "svga.h"
#include "text_font.h"
#include "window_manager.h"

namespace fallout {

// The maximum number of lines display monitor can hold. Once this value
// is reached earlier messages are thrown away.
#define DISPLAY_MONITOR_LINES_CAPACITY (100)

// The maximum length of a string in display monitor (in characters).
#define DISPLAY_MONITOR_LINE_LENGTH (80)

#define DISPLAY_MONITOR_MAX_WIDTH (200)
#define DISPLAY_MONITOR_HEIGHT (60)
#define DISPLAY_MONITOR_TEXT_INSETS (38)

#define DISPLAY_MONITOR_HALF_HEIGHT (DISPLAY_MONITOR_HEIGHT / 2)

#define DISPLAY_MONITOR_FONT (101)

#define DISPLAY_MONITOR_BEEP_DELAY (500U)

static void display_clear();
static void displayMonitorRefresh();
static void displayMonitorScrollUpOnMouseDown(int btn, int keyCode);
static void displayMonitorScrollDownOnMouseDown(int btn, int keyCode);
static void displayMonitorScrollUpOnMouseEnter(int btn, int keyCode);
static void displayMonitorScrollDownOnMouseEnter(int btn, int keyCode);
static void displayMonitorOnMouseExit(int btn, int keyCode);

static void consoleFileInit();
static void consoleFileReset();
static void consoleFileExit();
static void consoleFileAddMessage(const char* message);
static void consoleFileFlush();

// 0x51850C
static bool gDisplayMonitorInitialized = false;
static int gDisplayMonitorWindow = -1;

// The rectangle that display monitor occupies in the main interface window.
//
// 0x518510
static Rect gDisplayMonitorRect;

// 0x518520
static int gDisplayMonitorScrollDownButton = -1;

// 0x518524
static int gDisplayMonitorScrollUpButton = -1;

// 0x56DBFC
static char gDisplayMonitorLines[DISPLAY_MONITOR_LINES_CAPACITY][DISPLAY_MONITOR_LINE_LENGTH];

// 0x56FB3C
static unsigned char* gDisplayMonitorBackgroundFrmData;

// 0x56FB40
static int _max_disp;

// 0x56FB44
static bool gDisplayMonitorEnabled;

// 0x56FB48
static int _disp_curr;

// 0x56FB4C
static int _intface_full_width;

// 0x56FB50
static int gDisplayMonitorLinesCapacity;

// 0x56FB54
static int _disp_start;

// 0x56FB58
static unsigned int gDisplayMonitorLastBeepTimestamp;

static std::ofstream gConsoleFileStream;
static int gConsoleFilePrintCount = 0;

// 0x431610
int displayMonitorInit(int x, int availableWidth, int bottom)
{
    if (!gDisplayMonitorInitialized) {
        if (availableWidth <= DISPLAY_MONITOR_TEXT_INSETS) return -1;
        _intface_full_width = std::min(availableWidth, DISPLAY_MONITOR_MAX_WIDTH);
        const int panelY = std::max(0, bottom - DISPLAY_MONITOR_HEIGHT);
        gDisplayMonitorWindow = windowCreate(x, panelY, _intface_full_width,
            DISPLAY_MONITOR_HEIGHT, _colorTable[0], WINDOW_HIDDEN | WINDOW_DONT_MOVE_TOP);
        if (gDisplayMonitorWindow == -1) {
            return -1;
        }
        gDisplayMonitorRect = {
            0,
            0,
            _intface_full_width - 1,
            DISPLAY_MONITOR_HEIGHT - 1,
        };

        int oldFont = fontGetCurrent();
        fontSetCurrent(DISPLAY_MONITOR_FONT);

        gDisplayMonitorLinesCapacity = DISPLAY_MONITOR_LINES_CAPACITY;
        _max_disp = (DISPLAY_MONITOR_HEIGHT - 18) / std::max(1, fontGetLineHeight());
        _disp_start = 0;
        _disp_curr = 0;
        fontSetCurrent(oldFont);

        gDisplayMonitorBackgroundFrmData = (unsigned char*)internal_malloc(_intface_full_width * DISPLAY_MONITOR_HEIGHT);
        if (gDisplayMonitorBackgroundFrmData == nullptr) {
            windowDestroy(gDisplayMonitorWindow);
            gDisplayMonitorWindow = -1;
            return -1;
        }

        auto* background = windowGetBuffer(gDisplayMonitorWindow);
        if (background == nullptr) {
            windowDestroy(gDisplayMonitorWindow);
            gDisplayMonitorWindow = -1;
            internal_free(gDisplayMonitorBackgroundFrmData);
            gDisplayMonitorBackgroundFrmData = nullptr;
            return -1;
        }
        const auto rgb = [](int r, int g, int b) { return _colorTable[(r << 10) | (g << 5) | b]; };
        const ::maine::material_ui::Colors steel{
            rgb(4, 3, 2), rgb(10, 7, 5), rgb(15, 11, 8), rgb(5, 4, 3),
            rgb(15, 8, 4), rgb(20, 12, 7), 0, 0, 0, rgb(21, 16, 10)
        };
        ::maine::material_ui::texture(background, _intface_full_width, _intface_full_width,
            DISPLAY_MONITOR_HEIGHT, {0, 0, _intface_full_width, DISPLAY_MONITOR_HEIGHT}, steel, false);
        std::vector<uint8_t> panel(400 * 120 * 4);
        if (::maine::true_color_ui::readArtwork("maine/art/ui/panels/activity-log.rgba", panel)) {
            mainePaintIndexedArtwork(background, _intface_full_width, DISPLAY_MONITOR_HEIGHT,
                _intface_full_width, panel, 400, 120, 38, 18);
            mainePanelArtwork(gDisplayMonitorWindow, _intface_full_width, DISPLAY_MONITOR_HEIGHT,
                0, 0, _intface_full_width, DISPLAY_MONITOR_HEIGHT, background, _intface_full_width,
                panel, 400, 120, 38, 18);
        }
        blitBufferToBuffer(background, _intface_full_width, DISPLAY_MONITOR_HEIGHT,
            _intface_full_width, gDisplayMonitorBackgroundFrmData, _intface_full_width);

        gDisplayMonitorScrollUpButton = buttonCreate(gDisplayMonitorWindow,
            0,
            0,
            _intface_full_width,
            DISPLAY_MONITOR_HALF_HEIGHT,
            -1,
            -1,
            -1,
            -1,
            nullptr,
            nullptr,
            nullptr,
            0);
        if (gDisplayMonitorScrollUpButton != -1) {
            buttonSetMouseCallbacks(gDisplayMonitorScrollUpButton,
                displayMonitorScrollUpOnMouseEnter,
                displayMonitorOnMouseExit,
                displayMonitorScrollUpOnMouseDown,
                nullptr);
        }

        gDisplayMonitorScrollDownButton = buttonCreate(gDisplayMonitorWindow,
            0,
            DISPLAY_MONITOR_HALF_HEIGHT,
            _intface_full_width,
            DISPLAY_MONITOR_HEIGHT - DISPLAY_MONITOR_HALF_HEIGHT,
            -1,
            -1,
            -1,
            -1,
            nullptr,
            nullptr,
            nullptr,
            0);
        if (gDisplayMonitorScrollDownButton != -1) {
            buttonSetMouseCallbacks(gDisplayMonitorScrollDownButton,
                displayMonitorScrollDownOnMouseEnter,
                displayMonitorOnMouseExit,
                displayMonitorScrollDownOnMouseDown,
                nullptr);
        }

        gDisplayMonitorEnabled = true;
        gDisplayMonitorInitialized = true;

        // NOTE: Uninline.
        display_clear();

        // SFALL
        consoleFileInit();
    }

    return 0;
}

// 0x431800
int displayMonitorReset()
{
    // NOTE: Uninline.
    display_clear();

    // SFALL
    consoleFileReset();

    return 0;
}

// 0x43184C
void displayMonitorExit()
{
    if (gDisplayMonitorInitialized) {
        // SFALL
        consoleFileExit();

        internal_free(gDisplayMonitorBackgroundFrmData);
        gDisplayMonitorBackgroundFrmData = nullptr;
        if (gDisplayMonitorWindow != -1) {
            windowDestroy(gDisplayMonitorWindow);
            gDisplayMonitorWindow = -1;
        }
        gDisplayMonitorScrollUpButton = -1;
        gDisplayMonitorScrollDownButton = -1;
        gDisplayMonitorInitialized = false;
    }
}

// 0x43186C
void displayMonitorAddMessage(char* str)
{
    if (!gDisplayMonitorInitialized) {
        return;
    }

    // SFALL
    consoleFileAddMessage(str);

    int oldFont = fontGetCurrent();
    fontSetCurrent(DISPLAY_MONITOR_FONT);

    if (!isInCombat()) {
        unsigned int now = _get_bk_time();
        if (getTicksBetween(now, gDisplayMonitorLastBeepTimestamp) >= DISPLAY_MONITOR_BEEP_DELAY) {
            gDisplayMonitorLastBeepTimestamp = now;
            soundPlayFile("monitor");
        }
    }

    const int textWidth = _intface_full_width - DISPLAY_MONITOR_TEXT_INSETS;
    const char* remaining = str;
    bool first = true;
    do {
        auto* line = gDisplayMonitorLines[_disp_start];
        const int prefix = first ? 1 : 0;
        if (first) line[0] = '\x95';
        int length = 0;
        int lastSpace = -1;
        while (remaining[length] && remaining[length] != '\n'
            && length < DISPLAY_MONITOR_LINE_LENGTH - prefix - 1) {
            line[prefix + length] = remaining[length];
            line[prefix + length + 1] = '\0';
            if (length > 0 && fontGetStringWidth(line) > textWidth) break;
            if (remaining[length] == ' ') lastSpace = length;
            ++length;
        }

        const bool wrapped = remaining[length] && remaining[length] != '\n';
        if (wrapped && lastSpace > 0) length = lastSpace;
        line[prefix + length] = '\0';
        _disp_start = (_disp_start + 1) % gDisplayMonitorLinesCapacity;
        remaining += length;
        if (wrapped) {
            while (*remaining == ' ') ++remaining;
        }
        if (*remaining == '\n') ++remaining;
        first = false;
    } while (*remaining);

    fontSetCurrent(oldFont);
    _disp_curr = _disp_start;
    displayMonitorRefresh();
}

// NOTE: Inlined.
//
// 0x431A2C
static void display_clear()
{
    int index;

    if (gDisplayMonitorInitialized) {
        for (index = 0; index < gDisplayMonitorLinesCapacity; index++) {
            gDisplayMonitorLines[index][0] = '\0';
        }

        _disp_start = 0;
        _disp_curr = 0;
        displayMonitorRefresh();
    }
}

// 0x431A78
static void displayMonitorRefresh()
{
    if (!gDisplayMonitorInitialized) {
        return;
    }

    unsigned char* buf = windowGetBuffer(gDisplayMonitorWindow);
    if (buf == nullptr) {
        return;
    }

    blitBufferToBuffer(gDisplayMonitorBackgroundFrmData,
        _intface_full_width,
        DISPLAY_MONITOR_HEIGHT,
        _intface_full_width,
        buf,
        _intface_full_width);

    int oldFont = fontGetCurrent();
    fontSetCurrent(DISPLAY_MONITOR_FONT);

    for (int index = 0; index < _max_disp; index++) {
        int stringIndex = (_disp_curr + gDisplayMonitorLinesCapacity + index - _max_disp) % gDisplayMonitorLinesCapacity;
        const bool newest = index == _max_disp - 1 && _disp_curr == _disp_start;
        const int color = newest ? (31 << 10) | (29 << 5) | 23 : (25 << 10) | (23 << 5) | 18;
        fontDrawText(buf + (9 + index * fontGetLineHeight()) * _intface_full_width + 19,
            gDisplayMonitorLines[stringIndex], _intface_full_width - DISPLAY_MONITOR_TEXT_INSETS,
            _intface_full_width, _colorTable[color]);
    }

    windowRefreshRect(gDisplayMonitorWindow, &gDisplayMonitorRect);
    fontSetCurrent(oldFont);
}

// 0x431B70
static void displayMonitorScrollUpOnMouseDown(int btn, int keyCode)
{
    if ((gDisplayMonitorLinesCapacity + _disp_curr - 1) % gDisplayMonitorLinesCapacity != _disp_start) {
        _disp_curr = (gDisplayMonitorLinesCapacity + _disp_curr - 1) % gDisplayMonitorLinesCapacity;
        displayMonitorRefresh();
    }
}

// 0x431B9C
static void displayMonitorScrollDownOnMouseDown(int btn, int keyCode)
{
    if (_disp_curr != _disp_start) {
        _disp_curr = (_disp_curr + 1) % gDisplayMonitorLinesCapacity;
        displayMonitorRefresh();
    }
}

// 0x431BC8
static void displayMonitorScrollUpOnMouseEnter(int btn, int keyCode)
{
    gameMouseSetCursor(MOUSE_CURSOR_SMALL_ARROW_UP);
}

// 0x431BD4
static void displayMonitorScrollDownOnMouseEnter(int btn, int keyCode)
{
    gameMouseSetCursor(MOUSE_CURSOR_SMALL_ARROW_DOWN);
}

// 0x431BE0
static void displayMonitorOnMouseExit(int btn, int keyCode)
{
    gameMouseSetCursor(MOUSE_CURSOR_ARROW);
}

// 0x431BEC
void displayMonitorDisable()
{
    if (gDisplayMonitorEnabled) {
        buttonDisable(gDisplayMonitorScrollDownButton);
        buttonDisable(gDisplayMonitorScrollUpButton);
        gDisplayMonitorEnabled = false;
    }
}

// 0x431C14
void displayMonitorEnable()
{
    if (!gDisplayMonitorEnabled) {
        buttonEnable(gDisplayMonitorScrollDownButton);
        buttonEnable(gDisplayMonitorScrollUpButton);
        gDisplayMonitorEnabled = true;
    }
}

void displayMonitorHide()
{
    if (gDisplayMonitorWindow != -1) {
        windowHide(gDisplayMonitorWindow);
    }
}

void displayMonitorShow()
{
    if (gDisplayMonitorWindow != -1) {
        windowShow(gDisplayMonitorWindow);
        displayMonitorRefresh();
    }
}

static void consoleFileInit()
{
    char* consoleFilePath;
    configGetString(&gSfallConfig, SFALL_CONFIG_MISC_KEY, SFALL_CONFIG_CONSOLE_OUTPUT_FILE_KEY, &consoleFilePath);
    if (consoleFilePath != nullptr && *consoleFilePath == '\0') {
        consoleFilePath = nullptr;
    }

    if (consoleFilePath != nullptr) {
        gConsoleFileStream.open(consoleFilePath);
    }
}

static void consoleFileReset()
{
    if (gConsoleFileStream.is_open()) {
        gConsoleFilePrintCount = 0;
        gConsoleFileStream.flush();
    }
}

static void consoleFileExit()
{
    if (gConsoleFileStream.is_open()) {
        gConsoleFileStream.close();
    }
}

static void consoleFileAddMessage(const char* message)
{
    if (gConsoleFileStream.is_open()) {
        gConsoleFileStream << message << '\n';

        gConsoleFilePrintCount++;
        if (gConsoleFilePrintCount >= 20) {
            consoleFileFlush();
        }
    }
}

static void consoleFileFlush()
{
    if (gConsoleFileStream.is_open()) {
        gConsoleFilePrintCount = 0;
        gConsoleFileStream.flush();
    }
}

} // namespace fallout
