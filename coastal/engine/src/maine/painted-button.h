#pragma once

#include <array>

#include "color.h"
#include "maine/true-color-ui.h"

namespace fallout {

enum class MaineButtonState { Normal, Pressed, Disabled, Selected };

inline int maineArtworkSample(int pos, int dest, int src, int inset)
{
    const int edge = std::min(inset / 2, dest / 3);
    if (pos < edge) return pos * inset / edge;
    if (pos >= dest - edge) return src - (dest - pos) * inset / edge;
    return inset + (pos - edge) * (src - 2 * inset) / (dest - 2 * edge);
}

inline void mainePaintIndexedArtwork(unsigned char* pixels, int width, int height, int pitch,
    const std::vector<uint8_t>& image, int sourceWidth, int sourceHeight,
    int horizontalInset, int verticalInset)
{
    if (image.empty() || width <= 0 || height <= 0) {
        return;
    }

    for (int y = 0; y < height; ++y) {
        const int sy = maineArtworkSample(y, height, sourceHeight, verticalInset);
        for (int x = 0; x < width; ++x) {
            const int sx = maineArtworkSample(x, width, sourceWidth, horizontalInset);
            const auto* rgba = image.data() + (sy * sourceWidth + sx) * 4;
            if (rgba[3] >= 128) {
                pixels[y * pitch + x] = _colorTable[((rgba[0] >> 3) << 10)
                    | ((rgba[1] >> 3) << 5) | (rgba[2] >> 3)];
            }
        }
    }
}

// Draw over existing native panel buffers before labels and hit targets are added.
inline void mainePaintWindow(unsigned char* pixels, int width, int height, bool modal = false)
{
    const auto load = [](const char* path, int w, int h) {
        std::vector<uint8_t> art(static_cast<size_t>(w) * h * 4);
        if (!::maine::true_color_ui::readArtwork(path, art)) {
            art.clear();
        }
        return art;
    };
    static const auto window = load("maine/art/ui/panels/window.rgba", 640, 420);
    static const auto dialog = load("maine/art/ui/panels/modal.rgba", 520, 272);
    if (modal) {
        mainePaintIndexedArtwork(pixels, width, height, width, dialog, 520, 272, 32, 20);
    } else {
        mainePaintIndexedArtwork(pixels, width, height, width, window, 640, 420, 38, 34);
    }
}

// Use the same fixed edges as the indexed panel, at two physical samples per pixel.
inline bool maineWindowTrueColor(int owner, const unsigned char* native,
    int width, int height, bool modal = false)
{
    if (!native || width < 1 || height < 1 || width > 1024 || height > 768) return false;
    const auto load = [](const char* path, int w, int h) {
        std::vector<uint8_t> art(static_cast<size_t>(w) * h * 4);
        if (!::maine::true_color_ui::readArtwork(path, art)) art.clear();
        return art;
    };
    static const auto fullArt = load("maine/art/ui/panels/window.rgba", 640, 420);
    static const auto modalArt = load("maine/art/ui/panels/modal.rgba", 520, 272);
    const auto& source = modal ? modalArt : fullArt;
    if (source.empty()) return false;
    const int sourceWidth = modal ? 520 : 640;
    const int sourceHeight = modal ? 272 : 420;
    const int insetX = modal ? 32 : 38;
    const int insetY = modal ? 20 : 34;
    const int outputWidth = width * 2;
    const int outputHeight = height * 2;
    std::vector<uint8_t> rgba(static_cast<size_t>(outputWidth) * outputHeight * 4);
    for (int y = 0; y < outputHeight; ++y) {
        const int sy = maineArtworkSample(y, outputHeight, sourceHeight, insetY);
        for (int x = 0; x < outputWidth; ++x) {
            const int sx = maineArtworkSample(x, outputWidth, sourceWidth, insetX);
            const auto from = (static_cast<size_t>(sy) * sourceWidth + sx) * 4;
            const auto to = (static_cast<size_t>(y) * outputWidth + x) * 4;
            std::copy_n(source.data() + from, 4, rgba.data() + to);
        }
    }
    return ::maine::true_color_ui::artwork(owner, width, height,
        0, 0, width, height, native, width, rgba);
}

// Convert the painted faces to the active palette so the native button manager
// can switch states and redraw them through its normal input path.
inline const std::vector<uint8_t>& maineButtonArtwork(MaineButtonState state)
{
    constexpr int sourceWidth = 320;
    constexpr int sourceHeight = 80;
    constexpr std::array paths{
        "maine/art/ui/controls/normal.rgba",
        "maine/art/ui/controls/pressed.rgba",
        "maine/art/ui/controls/disabled.rgba",
        "maine/art/ui/controls/selected.rgba",
    };
    static const auto faces = [&] {
        std::array<std::vector<uint8_t>, paths.size()> images;
        for (size_t index = 0; index < paths.size(); ++index) {
            auto& image = images[index];
            image.resize(sourceWidth * sourceHeight * 4);
            if (!::maine::true_color_ui::readArtwork(paths[index], image)) {
                image.clear();
            }
        }
        return images;
    }();
    return faces[static_cast<size_t>(state)];
}

inline void mainePaintButton(unsigned char* pixels, int width, int height, MaineButtonState state, int pitch = 0)
{
    const auto& image = maineButtonArtwork(state);
    if (image.empty() || width <= 0 || height <= 0) {
        return;
    }

    mainePaintIndexedArtwork(pixels, width, height, pitch ? pitch : width, image, 320, 80, 36, 16);
}

inline std::vector<::maine::hd_ui::Pixel> maineArtworkPixels(
    int width, int height, const uint8_t* native, int nativePitch,
    const std::vector<uint8_t>& image, int sourceWidth, int sourceHeight,
    int insetX, int insetY, const uint8_t* background = nullptr)
{
    if (!native || width < 1 || height < 1 || width > 1024 || height > 768
        || nativePitch < width || sourceWidth < 1 || sourceHeight < 1
        || insetX < 0 || insetX > sourceWidth / 2 || insetY < 0 || insetY > sourceHeight / 2
        || image.size() != static_cast<size_t>(sourceWidth) * sourceHeight * 4) return {};
    const int pitch = width * 2;
    std::vector<uint8_t> rgba(static_cast<size_t>(width) * height * 16);
    for (int y = 0; y < height * 2; ++y) {
        const int sy = maineArtworkSample(y, height * 2, sourceHeight, insetY);
        for (int x = 0; x < pitch; ++x) {
            const int logical = y / 2 * width + x / 2;
            if (background && native[y / 2 * nativePitch + x / 2] != background[logical]) continue;
            const int sx = maineArtworkSample(x, pitch, sourceWidth, insetX);
            std::copy_n(image.data() + (sy * sourceWidth + sx) * 4,
                4, rgba.data() + (y * pitch + x) * 4);
        }
    }
    std::vector<::maine::hd_ui::Pixel> pixels;
    ::maine::hd_ui::capture(rgba, width, height, native, nativePitch, pixels);
    return pixels;
}

inline bool mainePanelArtwork(int owner, int windowWidth, int windowHeight,
    int x, int y, int width, int height, const uint8_t* native, int pitch,
    const std::vector<uint8_t>& image, int sourceWidth, int sourceHeight,
    int insetX, int insetY)
{
    auto pixels = maineArtworkPixels(width, height, native, pitch,
        image, sourceWidth, sourceHeight, insetX, insetY);
    return ::maine::hd_ui::put(owner, windowWidth, windowHeight, x, y, width, height, pixels);
}

inline std::vector<::maine::hd_ui::Pixel> maineButtonPixels(int width, int height,
    MaineButtonState state, const uint8_t* native, const uint8_t* background)
{
    return maineArtworkPixels(width, height, native, width, maineButtonArtwork(state),
        320, 80, 36, 16, background);
}

} // namespace fallout
