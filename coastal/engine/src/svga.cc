#include "svga.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>

#include <SDL.h>

#include "config.h"
#include "draw.h"
#include "interface.h"
#include "memory.h"
#include "maine/enhanced-display.h"
#include "maine/hd-character.h"
#include "maine/world-art.h"
#include "maine/hd-ui.h"
#include "map.h"
#include "color.h"
#include "mouse.h"
#include "win32.h"
#include "window_manager.h"
#include "window_manager_private.h"

namespace fallout {

static bool createRenderer(int width, int height);
static void destroyRenderer();
static void createEnhancedTexture();
static void freeEnhancedTexture();
static bool enhancedRequested = true;
static bool trueColorUiRequested = true;
static bool profileFrames = false;
static SDL_Texture* enhancedTexture = nullptr;
static SDL_Texture* hdTexture = nullptr;
static SDL_Texture* terrainTexture = nullptr;
static int terrainWidth = 0;
static int terrainHeight = 0;
static bool terrainTextureValid = false;
static SDL_Rect terrainCursor{};
static int hdWidth=0,hdHeight=0;
struct UiTexture {
    SDL_Texture* texture = nullptr;
    int width = 0;
    int height = 0;
};
static std::array<UiTexture, 12> uiTextures;
static size_t nextUiTexture = 0;

static SDL_Texture* acquireUiTexture(int width, int height)
{
    for (const auto& slot : uiTextures) {
        if (slot.texture && slot.width == width && slot.height == height) return slot.texture;
    }
    auto& slot = uiTextures[nextUiTexture];
    nextUiTexture = (nextUiTexture + 1) % uiTextures.size();
    if (slot.texture) SDL_DestroyTexture(slot.texture);
    slot = {SDL_CreateTexture(gSdlRenderer, SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING, width, height), width, height};
    if (slot.texture && (SDL_SetTextureBlendMode(slot.texture, SDL_BLENDMODE_BLEND) != 0
            || SDL_SetTextureScaleMode(slot.texture, SDL_ScaleModeNearest) != 0)) {
        SDL_DestroyTexture(slot.texture);
        slot = {};
    }
    return slot.texture;
}
static bool enhancedFullRefresh = true;
static SDL_Rect enhancedDirtyRect{};
static SDL_Rect baseDirtyRect{};
static SDL_Rect worldNativeDirty{};

static void invalidateBaseTexture()
{
    baseDirtyRect = {0, 0, gSdlTextureSurface->w, gSdlTextureSurface->h};
    worldNativeDirty = baseDirtyRect;
}

// screen rect
Rect _scr_size;

// 0x6ACA18
void (*_scr_blit)(unsigned char* src, int src_pitch, int a3, int src_x, int src_y, int src_width, int src_height, int dest_x, int dest_y) = _GNW95_ShowRect;

// 0x6ACA1C
void (*_zero_mem)() = nullptr;

SDL_Window* gSdlWindow = nullptr;
SDL_Surface* gSdlSurface = nullptr;
SDL_Renderer* gSdlRenderer = nullptr;
SDL_Texture* gSdlTexture = nullptr;
SDL_Surface* gSdlTextureSurface = nullptr;

// TODO: Remove once migration to update-render cycle is completed.
FpsLimiter sharedFpsLimiter;

// 0x4CAD08
int _init_mode_320_200()
{
    return _GNW95_init_mode_ex(320, 200, 8);
}

// 0x4CAD40
int _init_mode_320_400()
{
    return _GNW95_init_mode_ex(320, 400, 8);
}

// 0x4CAD5C
int _init_mode_640_480_16()
{
    return -1;
}

// 0x4CAD64
int _init_mode_640_480()
{
    return _init_vesa_mode(640, 480);
}

// 0x4CAD94
int _init_mode_640_400()
{
    return _init_vesa_mode(640, 400);
}

// 0x4CADA8
int _init_mode_800_600()
{
    return _init_vesa_mode(800, 600);
}

// 0x4CADBC
int _init_mode_1024_768()
{
    return _init_vesa_mode(1024, 768);
}

// 0x4CADD0
int _init_mode_1280_1024()
{
    return _init_vesa_mode(1280, 1024);
}

// 0x4CADF8
void _get_start_mode_()
{
}

// 0x4CADFC
void _zero_vid_mem()
{
    if (_zero_mem) {
        _zero_mem();
    }
}

static bool maineDeviceIsWeak()
{
    const long cores = sysconf(_SC_NPROCESSORS_ONLN);
    long long memoryKb = 0;
    FILE* info = fopen("/proc/meminfo", "r");
    if (info != nullptr) {
        char line[128];
        if (fgets(line, sizeof(line), info) != nullptr) sscanf(line, "MemTotal: %lld kB", &memoryKb);
        fclose(info);
    }
    return (cores > 0 && cores <= 4) || (memoryKb > 0 && memoryKb <= 3LL * 1024 * 1024);
}

// 0x4CAE1C
int _GNW95_init_mode_ex(int width, int height, int bpp)
{
    bool fullscreen = true;
    int scale = 1;
    bool trueColorChosen = false;

    // Optional classic fallback, read from the imported configuration.
    Config graphicsConfig;
    if (configInit(&graphicsConfig)) {
        if (configRead(&graphicsConfig, "ddraw.ini", false)) {
            int enabled;
            if (configGetInt(&graphicsConfig, "Maine", "EnhancedDisplay", &enabled))
                enhancedRequested = enabled != 0;
            if (configGetInt(&graphicsConfig, "Maine", "TrueColorUI", &enabled))
                trueColorUiRequested = enabled != 0;
            if (configGetInt(&graphicsConfig, "Maine", "ProfileFrames", &enabled))
                profileFrames = enabled != 0;
            if (configGetInt(&graphicsConfig, "Maine", "TrueColorWorld", &enabled)) {
                trueColorChosen = true;
                ::maine::hd_character::trueColorWorld = enabled != 0;
            }
        }
        configFree(&graphicsConfig);
    }
    if (!trueColorChosen && maineDeviceIsWeak()) {
        ::maine::hd_character::trueColorWorld = false;
        SDL_Log("MFW: weak device, TrueColorWorld off. Set [Maine] TrueColorWorld=1 to force it on.");
    }

    Config resolutionConfig;
    if (configInit(&resolutionConfig)) {
        if (configRead(&resolutionConfig, "f2_res.ini", false)) {
            int screenWidth;
            if (configGetInt(&resolutionConfig, "MAIN", "SCR_WIDTH", &screenWidth)) {
                width = screenWidth;
            }

            int screenHeight;
            if (configGetInt(&resolutionConfig, "MAIN", "SCR_HEIGHT", &screenHeight)) {
                height = screenHeight;
            }

            bool windowed;
            if (configGetBool(&resolutionConfig, "MAIN", "WINDOWED", &windowed)) {
                fullscreen = !windowed;
            }

            int scaleValue;
            if (configGetInt(&resolutionConfig, "MAIN", "SCALE_2X", &scaleValue)) {
                scale = scaleValue == 1 ? 2 : 1; // Accept only the supported modes.
                // Only allow scaling if resulting game resolution is >= 640x480
                if ((width / scale) < 640 || (height / scale) < 480) {
                    scale = 1;
                } else {
                    width /= scale;
                    height /= scale;
                }
            }
        }
        configFree(&resolutionConfig);
    }

#ifdef __ANDROID__
    fullscreen = true; // Android uses the entire landscape display.
    // Expand the logical canvas to the landscape aspect ratio. Keeping its
    // height preserves the size of controls and avoids stretching the artwork.
    SDL_DisplayMode displayMode;
    if (fullscreen && SDL_GetDesktopDisplayMode(0, &displayMode) == 0
        && displayMode.w > displayMode.h && displayMode.h > 0) {
        const auto displayWidth = (static_cast<long long>(height) * displayMode.w
            + displayMode.h / 2) / displayMode.h;
        if (displayWidth >= 640 && displayWidth <= INT_MAX / scale) {
            width = static_cast<int>(displayWidth);
        }
    }
#endif

    if (_GNW95_init_window(width, height, fullscreen, scale) == -1) {
        return -1;
    }

    if (directDrawInit(width, height, bpp) == -1) {
        return -1;
    }

    _scr_size.left = 0;
    _scr_size.top = 0;
    _scr_size.right = width - 1;
    _scr_size.bottom = height - 1;

    _mouse_blit_trans = nullptr;
    _scr_blit = _GNW95_ShowRect;
    _zero_mem = _GNW95_zero_vid_mem;
    _mouse_blit = _GNW95_ShowRect;

    return 0;
}

// 0x4CAECC
int _init_vesa_mode(int width, int height)
{
    return _GNW95_init_mode_ex(width, height, 8);
}

// 0x4CAEDC
int _GNW95_init_window(int width, int height, bool fullscreen, int scale)
{
    if (gSdlWindow == nullptr) {
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");

        Uint32 windowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI;

        if (fullscreen) {
            #ifdef __ANDROID__
            windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
#else
            windowFlags |= SDL_WINDOW_FULLSCREEN;
#endif
        }

        gSdlWindow = SDL_CreateWindow(gProgramWindowTitle, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width * scale, height * scale, windowFlags);
        if (gSdlWindow == nullptr) {
            return -1;
        }

        if (!createRenderer(width, height)) {
            destroyRenderer();

            SDL_DestroyWindow(gSdlWindow);
            gSdlWindow = nullptr;

            return -1;
        }
    }

    return 0;
}

// 0x4CAF9C
int directDrawInit(int width, int height, int bpp)
{
    if (gSdlSurface != nullptr) {
        unsigned char* palette = directDrawGetPalette();
        directDrawFree();

        if (directDrawInit(width, height, bpp) == -1) {
            return -1;
        }

        directDrawSetPalette(palette);

        return 0;
    }

    gSdlSurface = SDL_CreateRGBSurface(0, width, height, bpp, 0, 0, 0, 0);

    SDL_Color colors[256];
    for (int index = 0; index < 256; index++) {
        colors[index].r = index;
        colors[index].g = index;
        colors[index].b = index;
        colors[index].a = 255;
    }

    SDL_SetPaletteColors(gSdlSurface->format->palette, colors, 0, 256);

    return 0;
}

// 0x4CB1B0
void directDrawFree()
{
    if (gSdlSurface != nullptr) {
        SDL_FreeSurface(gSdlSurface);
        gSdlSurface = nullptr;
    }
}

// 0x4CB310
void directDrawSetPaletteInRange(unsigned char* palette, int start, int count)
{
    if (gSdlSurface != nullptr && gSdlSurface->format->palette != nullptr) {
        SDL_Color colors[256];

        if (count != 0) {
            for (int index = 0; index < count; index++) {
                colors[index].r = palette[index * 3] << 2;
                colors[index].g = palette[index * 3 + 1] << 2;
                colors[index].b = palette[index * 3 + 2] << 2;
                colors[index].a = 255;
            }
        }

        SDL_SetPaletteColors(gSdlSurface->format->palette, colors, start, count);
        SDL_BlitSurface(gSdlSurface, nullptr, gSdlTextureSurface, nullptr);
        invalidateBaseTexture();
        enhancedFullRefresh = true;
    }
}

// 0x4CB568
void directDrawSetPalette(unsigned char* palette)
{
    if (gSdlSurface != nullptr && gSdlSurface->format->palette != nullptr) {
        SDL_Color colors[256];

        for (int index = 0; index < 256; index++) {
            colors[index].r = palette[index * 3] << 2;
            colors[index].g = palette[index * 3 + 1] << 2;
            colors[index].b = palette[index * 3 + 2] << 2;
            colors[index].a = 255;
        }

        SDL_SetPaletteColors(gSdlSurface->format->palette, colors, 0, 256);
        SDL_BlitSurface(gSdlSurface, nullptr, gSdlTextureSurface, nullptr);
        invalidateBaseTexture();
        enhancedFullRefresh = true;
    }
}

// 0x4CB68C
unsigned char* directDrawGetPalette()
{
    // 0x6ACA24
    static unsigned char palette[768];

    if (gSdlSurface != nullptr && gSdlSurface->format->palette != nullptr) {
        SDL_Color* colors = gSdlSurface->format->palette->colors;

        for (int index = 0; index < 256; index++) {
            SDL_Color* color = &(colors[index]);
            palette[index * 3] = color->r >> 2;
            palette[index * 3 + 1] = color->g >> 2;
            palette[index * 3 + 2] = color->b >> 2;
        }
    }

    return palette;
}

// 0x4CB850
void _GNW95_ShowRect(unsigned char* src, int srcPitch, int a3, int srcX, int srcY, int srcWidth, int srcHeight, int destX, int destY)
{
    blitBufferToBuffer(src + srcPitch * srcY + srcX, srcWidth, srcHeight, srcPitch, (unsigned char*)gSdlSurface->pixels + gSdlSurface->pitch * destY + destX, gSdlSurface->pitch);

    SDL_Rect srcRect;
    srcRect.x = destX;
    srcRect.y = destY;
    srcRect.w = srcWidth;
    srcRect.h = srcHeight;

    SDL_Rect destRect;
    destRect.x = destX;
    destRect.y = destY;
    if (SDL_BlitSurface(gSdlSurface, &srcRect, gSdlTextureSurface, &destRect) != 0
        || SDL_RectEmpty(&destRect)) {
        return;
    }

    SDL_UnionRect(&baseDirtyRect, &destRect, &baseDirtyRect);
    SDL_UnionRect(&worldNativeDirty, &destRect, &worldNativeDirty);
    if (enhancedTexture && !enhancedFullRefresh) {
        // Scale2x also reads the four neighbors of each source pixel.
        const int left = std::max(0, destRect.x - 1);
        const int top = std::max(0, destRect.y - 1);
        const int right = std::min(gSdlTextureSurface->w, destRect.x + destRect.w + 1);
        const int bottom = std::min(gSdlTextureSurface->h, destRect.y + destRect.h + 1);
        const SDL_Rect affected{left, top, right - left, bottom - top};
        SDL_UnionRect(&enhancedDirtyRect, &affected, &enhancedDirtyRect);
    }
}

// Clears drawing surface.
//
// 0x4CBBC8
void _GNW95_zero_vid_mem()
{
    if (!gProgramIsActive) {
        return;
    }

    unsigned char* surface = (unsigned char*)gSdlSurface->pixels;
    for (int y = 0; y < gSdlSurface->h; y++) {
        memset(surface, 0, gSdlSurface->w);
        surface += gSdlSurface->pitch;
    }

    SDL_BlitSurface(gSdlSurface, nullptr, gSdlTextureSurface, nullptr);
    invalidateBaseTexture();
    enhancedFullRefresh = true;
}

int screenGetWidth()
{
    // TODO: Make it on par with _xres;
    return rectGetWidth(&_scr_size);
}

int screenGetHeight()
{
    // TODO: Make it on par with _yres.
    return rectGetHeight(&_scr_size);
}

int screenGetVisibleHeight()
{
    return screenGetHeight();
}

static bool createRenderer(int width, int height)
{
    gSdlRenderer = SDL_CreateRenderer(gSdlWindow, -1, 0);
    if (gSdlRenderer == nullptr) {
        return false;
    }

    if (SDL_RenderSetLogicalSize(gSdlRenderer, width, height) != 0) {
        return false;
    }

    gSdlTexture = SDL_CreateTexture(gSdlRenderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, width, height);
    if (gSdlTexture == nullptr) {
        return false;
    }

    Uint32 format;
    if (SDL_QueryTexture(gSdlTexture, &format, nullptr, nullptr, nullptr) != 0) {
        return false;
    }

    gSdlTextureSurface = SDL_CreateRGBSurfaceWithFormat(0, width, height, SDL_BITSPERPIXEL(format), format);
    if (gSdlTextureSurface == nullptr) {
        return false;
    }

    SDL_SetTextureScaleMode(gSdlTexture, SDL_ScaleModeNearest);
    invalidateBaseTexture();
    createEnhancedTexture();
    return true;
}

static void freeEnhancedTexture()
{
    if (enhancedTexture != nullptr) SDL_DestroyTexture(enhancedTexture);
    enhancedTexture = nullptr;
    enhancedFullRefresh = true;
}

static void createEnhancedTexture()
{
    freeEnhancedTexture();
    if (!enhancedRequested || !gSdlRenderer || !gSdlTextureSurface) return;
    int w = gSdlTextureSurface->w, h = gSdlTextureSurface->h;
    if (!maine::enhancedDisplaySize(w, h)) return;
    SDL_RendererInfo info;
    if (SDL_GetRendererInfo(gSdlRenderer, &info) != 0) return;
    if ((info.max_texture_width > 0 && 2*w > info.max_texture_width) ||
        (info.max_texture_height > 0 && 2*h > info.max_texture_height)) return;
    enhancedTexture = SDL_CreateTexture(gSdlRenderer, SDL_PIXELFORMAT_RGB888,
        SDL_TEXTUREACCESS_STREAMING, 2*w, 2*h);
    if (enhancedTexture && SDL_SetTextureScaleMode(enhancedTexture, SDL_ScaleModeNearest) != 0)
        freeEnhancedTexture();
}

bool toggleEnhancedDisplay()
{
    enhancedRequested = enhancedTexture == nullptr;
    createEnhancedTexture();
    return enhancedTexture != nullptr;
}

static void destroyRenderer()
{
    if (terrainTexture) SDL_DestroyTexture(terrainTexture);
    terrainTexture = nullptr;
    terrainTextureValid = false;
    terrainCursor = {};
    if (hdTexture) SDL_DestroyTexture(hdTexture);
    hdTexture=nullptr; hdWidth=hdHeight=0;
    for (auto& slot : uiTextures) {
        if (slot.texture) SDL_DestroyTexture(slot.texture);
        slot = {};
    }
    nextUiTexture = 0;
    freeEnhancedTexture();
    if (gSdlTextureSurface != nullptr) {
        SDL_FreeSurface(gSdlTextureSurface);
        gSdlTextureSurface = nullptr;
    }

    if (gSdlTexture != nullptr) {
        SDL_DestroyTexture(gSdlTexture);
        gSdlTexture = nullptr;
    }

    if (gSdlRenderer != nullptr) {
        SDL_DestroyRenderer(gSdlRenderer);
        gSdlRenderer = nullptr;
    }
}

void handleWindowSizeChanged()
{
    destroyRenderer();
    if (!createRenderer(screenGetWidth(), screenGetHeight())) {
        destroyRenderer();
        return;
    }
    if (gSdlSurface) SDL_BlitSurface(gSdlSurface, nullptr, gSdlTextureSurface, nullptr);
    enhancedFullRefresh = true;
}

static void scrollPresentedBytes(unsigned char* pixels, int pitch, int width, int height, int bpp, int shiftX, int shiftY)
{
    if (pixels == nullptr || bpp <= 0 || width <= 0 || height <= 0) return;
    const int destX = std::max(shiftX, 0);
    const int destY = std::max(shiftY, 0);
    const int srcX = destX - shiftX;
    const int srcY = destY - shiftY;
    const int copyW = width - std::abs(shiftX);
    const int copyH = height - std::abs(shiftY);
    if (copyW <= 0 || copyH <= 0) return;
    const int rowBytes = copyW * bpp;
    const bool downward = shiftY > 0 || (shiftY == 0 && shiftX > 0);
    for (int row = 0; row < copyH; ++row) {
        const int y = downward ? copyH - 1 - row : row;
        unsigned char* src = pixels + (srcY + y) * pitch + srcX * bpp;
        unsigned char* dst = pixels + (destY + y) * pitch + destX * bpp;
        memmove(dst, src, static_cast<size_t>(rowBytes));
    }
}

void displayScroll(int shiftX, int shiftY)
{
    if (gSdlSurface == nullptr || gSdlTextureSurface == nullptr || (shiftX == 0 && shiftY == 0)) return;
    if (std::abs(shiftX) >= gSdlSurface->w || std::abs(shiftY) >= gSdlSurface->h) return;
    if (!SDL_MUSTLOCK(gSdlSurface)) {
        scrollPresentedBytes(static_cast<unsigned char*>(gSdlSurface->pixels), gSdlSurface->pitch,
            gSdlSurface->w, gSdlSurface->h, 1, shiftX, shiftY);
    }
    if (!SDL_MUSTLOCK(gSdlTextureSurface) && gSdlTextureSurface->format != nullptr) {
        scrollPresentedBytes(static_cast<unsigned char*>(gSdlTextureSurface->pixels), gSdlTextureSurface->pitch,
            gSdlTextureSurface->w, gSdlTextureSurface->h, gSdlTextureSurface->format->BytesPerPixel, shiftX, shiftY);
    }
    baseDirtyRect = {0, 0, gSdlTextureSurface->w, gSdlTextureSurface->h};
    worldNativeDirty = baseDirtyRect;
    if (enhancedTexture) enhancedFullRefresh = true;
}

// Draw only native-visible player pixels. Native clipping, map ownership,
// palette fades and software cursor all take precedence over HD detail.
static void renderTrueColorWorld(const int* owners, const SDL_Rect& nativeDirty, bool ownersChanged) {
    auto& o=::maine::hd_character::overlay;
    const bool allowWorldArtwork = ::maine::hd_character::trueColorWorld
        || (::maine::hd_character::enabled() && enhancedRequested);
    if (!allowWorldArtwork || !owners || !gSdlSurface || (o.cells.empty() && o.terrain.empty()) || SDL_MUSTLOCK(gSdlSurface)) {
        terrainTextureValid = false;
        return;
    }
    Window* map=windowGetWindow(gIsoWindow);
    if (!map || map->buffer!=o.buffer || (map->flags & WINDOW_HIDDEN) || map->rect.left!=0 || map->rect.top!=0) {
        terrainTextureValid = false;
        return;
    }
    Rect mouse;mouseGetRect(&mouse);bool showMouse=mouseCursorIsDrawn();
    const auto* pal=gSdlSurface->format->palette;if(!pal||pal->ncolors<256)return;
    const auto* screen=static_cast<const unsigned char*>(gSdlSurface->pixels);
    int brightest=0, reference=0;
    for(int k=0;k<256;++k){
        const auto* base=_cmap+3*k;
        int intensity=(base[0]+base[1]+base[2])*4;
        if(intensity>brightest){
            brightest=intensity;
            auto current=pal->colors[k];
            reference=current.r+current.g+current.b;
        }
    }
    const int blackFade=brightest?std::clamp(reference*256/brightest,0,256):0;
    const auto fadeFor = [&](int index) {
        const auto col = pal->colors[index];
        const auto* original = _cmap + 3 * index;
        const int before = (original[0] + original[1] + original[2]) * 4;
        return before ? std::clamp((col.r + col.g + col.b) * 256 / before, 0, 256) : blackFade;
    };
    const auto visible = [&](int x, int y, uint8_t index) {
        return screen[y * gSdlSurface->pitch + x] == index
            && map->buffer[y * map->width + x] == index
            && (!showMouse || x < mouse.left || x > mouse.right || y < mouse.top || y > mouse.bottom)
            && owners[y * gSdlSurface->w + x] == gIsoWindow;
    };
    if (!o.terrain.empty()) {
        const int width = std::min({o.width, map->width, gSdlSurface->w});
        const int height = std::min({o.height, map->height, gSdlSurface->h});
        if (terrainTexture && (terrainWidth != width || terrainHeight != height)) {
            SDL_DestroyTexture(terrainTexture);
            terrainTexture = nullptr;
            terrainTextureValid = false;
        }
        if (!terrainTexture && width > 0 && height > 0) {
            terrainTexture = SDL_CreateTexture(gSdlRenderer, SDL_PIXELFORMAT_RGBA32,
                SDL_TEXTUREACCESS_STREAMING, width, height);
            if (terrainTexture && (SDL_SetTextureBlendMode(terrainTexture, SDL_BLENDMODE_BLEND) != 0
                    || SDL_SetTextureScaleMode(terrainTexture, SDL_ScaleModeNearest) != 0)) {
                SDL_DestroyTexture(terrainTexture);
                terrainTexture = nullptr;
            }
            terrainWidth = width;
            terrainHeight = height;
        }
        const SDL_Rect target{0, 0, width, height};
        const SDL_Rect cursor = showMouse ? SDL_Rect{mouse.left, mouse.top,
            mouse.right - mouse.left + 1, mouse.bottom - mouse.top + 1} : SDL_Rect{};
        SDL_Rect dirty = nativeDirty;
        if (!terrainTextureValid || o.terrainReset || ownersChanged) {
            dirty = target;
        } else {
            if (o.terrainDirty.right >= o.terrainDirty.left) {
                const auto& changed = o.terrainDirty;
                const SDL_Rect overlayDirty{changed.left, changed.top,
                    changed.right - changed.left + 1, changed.bottom - changed.top + 1};
                SDL_UnionRect(&dirty, &overlayDirty, &dirty);
            }
            if (!SDL_RectEquals(&cursor, &terrainCursor)) {
                SDL_UnionRect(&dirty, &cursor, &dirty);
                SDL_UnionRect(&dirty, &terrainCursor, &dirty);
            }
        }
        SDL_Rect update{};
        if (terrainTexture && SDL_IntersectRect(&dirty, &target, &update)) {
            void* pixels = nullptr;
            int pitch = 0;
            terrainTextureValid = SDL_LockTexture(terrainTexture, &update, &pixels, &pitch) == 0;
            if (terrainTextureValid) {
                std::array<int, 256> fade{};
                for (int index = 0; index < 256; ++index) fade[index] = fadeFor(index);
                for (int y = update.y; y < update.y + update.h; ++y) {
                    auto* row = static_cast<uint8_t*>(pixels) + (y - update.y) * pitch;
                    const auto* terrainRow = o.terrain.data() + y * o.width;
                    const auto* screenRow = screen + y * gSdlSurface->pitch;
                    const auto* mapRow = map->buffer + y * map->width;
                    const auto* ownerRow = owners + y * gSdlSurface->w;
                    const bool cursorRow = showMouse && y >= mouse.top && y <= mouse.bottom;
                    for (int x = update.x; x < update.x + update.w; ++x) {
                        auto* destination = row + (x - update.x) * 4;
                        const auto& pixel = terrainRow[x];
                        const int index = pixel.expected;
                        const int shade = fade[index];
                        if (pixel.rgba[3] == 0 || shade == 0 || ownerRow[x] != gIsoWindow
                            || screenRow[x] != index || mapRow[x] != index
                            || (cursorRow && x >= mouse.left && x <= mouse.right)) {
                            std::memset(destination, 0, 4);
                            continue;
                        }
                        if (shade == 256) {
                            std::memcpy(destination, pixel.rgba.data(), 4);
                        } else {
                            for (int channel = 0; channel < 3; ++channel) {
                                destination[channel] = static_cast<uint8_t>(pixel.rgba[channel] * shade / 256);
                            }
                        }
                        destination[3] = 255;
                    }
                }
                SDL_UnlockTexture(terrainTexture);
                terrainCursor = cursor;
                o.terrainDirty = {0, 0, -1, -1};
                o.terrainReset = false;
            }
        }
        if (terrainTexture && terrainTextureValid) SDL_RenderCopy(gSdlRenderer, terrainTexture, nullptr, &target);
    }
    if (o.cells.empty()) return;
    int l=std::max(0,o.bounds.left),t=std::max(0,o.bounds.top),r=std::min(gSdlSurface->w-1,o.bounds.right),b=std::min(gSdlSurface->h-1,o.bounds.bottom);
    if(l>r||t>b||r-l>=1024||b-t>=768)return;
    int w=(r-l+1)*4,h=(b-t+1)*4;
    SDL_RendererInfo limits{};
    if(SDL_GetRendererInfo(gSdlRenderer,&limits)==0 &&
       ((limits.max_texture_width>0 && w>limits.max_texture_width) ||
        (limits.max_texture_height>0 && h>limits.max_texture_height))) return;
    if (!hdTexture || hdWidth!=w || hdHeight!=h) {
        if(hdTexture)SDL_DestroyTexture(hdTexture);
        hdTexture=SDL_CreateTexture(gSdlRenderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,w,h);
        if(!hdTexture)return;hdWidth=w;hdHeight=h;
        if(SDL_SetTextureBlendMode(hdTexture,SDL_BLENDMODE_BLEND)!=0||SDL_SetTextureScaleMode(hdTexture,SDL_ScaleModeNearest)!=0){SDL_DestroyTexture(hdTexture);hdTexture=nullptr;return;}
    }
    // Reuse the owned RGBA surface for world presentation. Transparent cells
    // leave the indexed compatibility layer visible.
    static ::maine::world_art::Surface worldSurface;
    if (worldSurface.width != w || worldSurface.height != h) {
        if (!worldSurface.resize(w,h)) return;
    }
    auto& rgba = worldSurface.pixels;
    std::fill(rgba.begin(),rgba.end(),uint8_t(0));
    bool any=false;
    for(const auto& entry:o.cells){int x=entry.first%o.width,y=entry.first/o.width;const auto& c=entry.second;
      if(x<l||x>r||y<t||y>b||!visible(x,y,c.expected))continue;
      const int fade=fadeFor(c.expected);
      if(!fade)continue;
      for(int j=0;j<4;j++)for(int i=0;i<4;i++){const auto* src=&c.rgba[(j*4+i)*4];auto* dst=&rgba[(size_t((y-t)*4+j)*w+(x-l)*4+i)*4];for(int k=0;k<3;k++)dst[k]=uint8_t(src[k]*fade/256);dst[3]=src[3];any|=dst[3]!=0;}
    }
    if(any&&SDL_UpdateTexture(hdTexture,nullptr,rgba.data(),w*4)==0){SDL_Rect dst{l,t,r-l+1,b-t+1};SDL_RenderCopy(gSdlRenderer,hdTexture,nullptr,&dst);}
}

// Present HD window cells only where the native window remains visible.
static void renderHdWindows(const int* owners) {
    // True-color UI is independent of optional 2x world scaling.
    if (!trueColorUiRequested || !gSdlSurface || SDL_MUSTLOCK(gSdlSurface)) return;
    const auto* pal=gSdlSurface->format->palette;
    if (!pal || pal->ncolors<256) return;
    const auto* screen=static_cast<const uint8_t*>(gSdlSurface->pixels);
    Rect mouse; mouseGetRect(&mouse);
    // Compute the fallback fade once per frame, not once per black UI pixel.
    int brightest=0, reference=0;
    for(int k=0;k<256;++k) {
        const auto* base=_cmap+3*k;
        int intensity=(base[0]+base[1]+base[2])*4;
        if(intensity>brightest) {
            brightest=intensity;
            auto current=pal->colors[k];
            reference=current.r+current.g+current.b;
        }
    }
    const unsigned blackFade=brightest?std::clamp(reference*256/brightest,0,256):0;
    static ::maine::world_art::Surface uiSurface;
    SDL_RendererInfo limits{};
    const bool haveLimits=SDL_GetRendererInfo(gSdlRenderer,&limits)==0;
    std::array<unsigned, 256> paletteFade{};
    for (unsigned k = 0; k < paletteFade.size(); ++k) {
        const auto current = pal->colors[k];
        const auto* base = _cmap + 3 * k;
        const int before = (base[0] + base[1] + base[2]) * 4;
        const int after = current.r + current.g + current.b;
        paletteFade[k] = before ? std::clamp(after * 256 / before, 0, 256) : blackFade;
    }
    const bool showCursor = mouseCursorIsDrawn();
    for (const auto& entry : ::maine::hd_ui::layers) {
        int owner=entry.first; const auto& layer=entry.second;
        Window* win=windowGetWindow(owner);
        if (!win || !win->buffer || (win->flags & WINDOW_HIDDEN) || win->width!=layer.width || win->height!=layer.height) continue;
        int w=layer.width*2,h=layer.height*2;
        if(haveLimits && ((limits.max_texture_width>0 && w>limits.max_texture_width) ||
                          (limits.max_texture_height>0 && h>limits.max_texture_height))) continue;
        if (uiSurface.width != w || uiSurface.height != h) {
            if (!uiSurface.resize(w,h)) continue;
        }
        auto& rgba = uiSurface.pixels;
        std::fill(rgba.begin(),rgba.end(),uint8_t(0));
        bool any=false;
        for (const auto& cell : layer.cells) {
            int x=cell.first%layer.width,y=cell.first/layer.width;
            int sx=win->rect.left+x,sy=win->rect.top+y;
            if(sx<0||sy<0||sx>=gSdlSurface->w||sy>=gSdlSurface->h)continue;
            bool cursor=showCursor&&sx>=mouse.left&&sx<=mouse.right&&sy>=mouse.top&&sy<=mouse.bottom;
            const auto& p = cell.second;
            const auto native = win->buffer[y * layer.width + x];
            const auto displayed = screen[sy * gSdlSurface->pitch + sx];
            if (cursor || native != p.expected || displayed != p.expected) continue;
            uint8_t pixels[16];
            if (!::maine::hd_ui::composite(p, native, displayed, owner,
                    owners[sy * gSdlSurface->w + sx], false, paletteFade[p.expected], pixels)) continue;
            for(int j=0;j<2;j++)for(int i=0;i<2;i++)for(int k=0;k<4;k++)rgba[(size_t(y*2+j)*w+x*2+i)*4+k]=pixels[(j*2+i)*4+k];
            any=true;
        }
        if(!any)continue;
        auto* uiTexture = acquireUiTexture(w, h);
        if (!uiTexture) continue;
        if(SDL_UpdateTexture(uiTexture,nullptr,rgba.data(),w*4)==0){
            SDL_Rect dst{win->rect.left,win->rect.top,layer.width,layer.height}; SDL_RenderCopy(gSdlRenderer,uiTexture,nullptr,&dst);
        }
    }
}

void renderPresent()
{
    if (!gSdlRenderer || !gSdlTextureSurface || !gSdlTexture) return;
    const SDL_Rect nativeDirty = worldNativeDirty;
    worldNativeDirty = {};
    const Uint64 started = profileFrames ? SDL_GetPerformanceCounter() : 0;
    if (enhancedTexture && (enhancedFullRefresh || !SDL_RectEmpty(&enhancedDirtyRect))) {
        const SDL_Rect source = enhancedFullRefresh
            ? SDL_Rect{0, 0, gSdlTextureSurface->w, gSdlTextureSurface->h}
            : enhancedDirtyRect;
        const SDL_Rect destination{source.x * 2, source.y * 2, source.w * 2, source.h * 2};
        void* pixels = nullptr;
        int pitch = 0;
        bool ok = false;
        if (SDL_LockTexture(enhancedTexture, &destination, &pixels, &pitch) == 0) {
            if (pitch > 0 && pitch % 4 == 0 && gSdlTextureSurface->pitch % 4 == 0 &&
                gSdlTextureSurface->format->format == SDL_PIXELFORMAT_RGB888 &&
                !SDL_MUSTLOCK(gSdlTextureSurface)) {
                ok = maine::scaleDisplayRegion2x(static_cast<const std::uint32_t*>(gSdlTextureSurface->pixels),
                    gSdlTextureSurface->w, gSdlTextureSurface->h, gSdlTextureSurface->pitch/4,
                    static_cast<std::uint32_t*>(pixels), pitch/4,
                    source.x, source.y, source.x + source.w, source.y + source.h);
            }
            SDL_UnlockTexture(enhancedTexture);
        }
        if (ok) {
            enhancedFullRefresh = false;
            enhancedDirtyRect = {};
        } else {
            freeEnhancedTexture();
        }
    }
    int uploadedBasePixels = 0;
    SDL_RenderClear(gSdlRenderer);
    if (!enhancedTexture || SDL_RenderCopy(gSdlRenderer, enhancedTexture, nullptr, nullptr) != 0) {
        if (enhancedTexture) freeEnhancedTexture();
        if (!SDL_RectEmpty(&baseDirtyRect)) {
            const auto* source = static_cast<const unsigned char*>(gSdlTextureSurface->pixels)
                + baseDirtyRect.y * gSdlTextureSurface->pitch
                + baseDirtyRect.x * gSdlTextureSurface->format->BytesPerPixel;
            if (SDL_UpdateTexture(gSdlTexture, &baseDirtyRect, source, gSdlTextureSurface->pitch) == 0) {
                uploadedBasePixels = baseDirtyRect.w * baseDirtyRect.h;
                baseDirtyRect = {};
            }
        }
        if (SDL_RectEmpty(&baseDirtyRect)) SDL_RenderCopy(gSdlRenderer, gSdlTexture, nullptr, nullptr);
    }
    bool ownersChanged = false;
    const int* windowOwners = nullptr;
    if (gSdlSurface && !SDL_MUSTLOCK(gSdlSurface)) {
        windowOwners = windowVisibilityMap(gSdlSurface->w, gSdlSurface->h, &ownersChanged);
    }
    const Uint64 worldStarted = profileFrames ? SDL_GetPerformanceCounter() : 0;
    renderTrueColorWorld(windowOwners, nativeDirty, ownersChanged);
    const Uint64 uiStarted = profileFrames ? SDL_GetPerformanceCounter() : 0;
    renderHdWindows(windowOwners);
    const Uint64 presentStarted = profileFrames ? SDL_GetPerformanceCounter() : 0;
    SDL_RenderPresent(gSdlRenderer);
    if (profileFrames) {
        static Uint64 last = 0;
        static Uint64 intervalTotal = 0, intervalWorst = 0;
        static Uint64 baseTotal = 0, worldTotal = 0, uiTotal = 0, presentTotal = 0;
        static unsigned samples = 0, slowFrames = 0, baseUploads = 0;
        static Uint64 basePixels = 0;
        const auto finished = SDL_GetPerformanceCounter();
        if (last != 0) {
            const auto interval = finished - last;
            intervalTotal += interval;
            slowFrames += interval > SDL_GetPerformanceFrequency() / 40;
            baseUploads += uploadedBasePixels > 0;
            basePixels += uploadedBasePixels;
            intervalWorst = std::max(intervalWorst, interval);
            baseTotal += worldStarted - started;
            worldTotal += uiStarted - worldStarted;
            uiTotal += presentStarted - uiStarted;
            presentTotal += finished - presentStarted;
            if (++samples == 300) {
                const double ms = 1000.0 / SDL_GetPerformanceFrequency();
                SDL_Log("MFW frame profile (ms): interval avg %.2f, worst %.2f; base %.2f, world %.2f, UI %.2f, present %.2f; >25 ms %u/%u; base uploads %u, %.2f MP",
                    intervalTotal * ms / samples, intervalWorst * ms, baseTotal * ms / samples,
                    worldTotal * ms / samples, uiTotal * ms / samples, presentTotal * ms / samples,
                    slowFrames, samples, baseUploads, basePixels / 1000000.0);
                samples = slowFrames = baseUploads = 0;
                basePixels = 0;
                intervalTotal = intervalWorst = baseTotal = worldTotal = uiTotal = presentTotal = 0;
            }
        }
        last = finished;
    }
}

} // namespace fallout
