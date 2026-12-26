#pragma once
#include "art.h"
#include "maine/hd-character.h"
#include "maine/hd-ui.h"
#include "maine/png-decode.h"
#include <cstdlib>
#include <filesystem>
#include <string>
#include <unordered_map>
namespace maine::png_art {
using namespace fallout;
struct Sprite { std::string path; bool sheet = false; int rank = 0; };
inline std::unordered_map<std::string, Sprite>& index()
{
    static std::unordered_map<std::string, Sprite> sprites;
    static bool ready = false;
    if (ready) return sprites;
    ready = true;
    namespace fs = std::filesystem;
    const char* roots[] = {
        "art-32bit",
        "assets/art-32bit",
        "../assets/art-32bit",
        "../../assets/art-32bit",
        "../../../assets/art-32bit",
        "../../../../assets/art-32bit",
        "../../../../../assets/art-32bit",
    };
    fs::path root;
    std::error_code error;
    for (const char* candidate : roots) {
        if (fs::is_directory(candidate, error)) { root = candidate; break; }
    }
    if (root.empty()) return sprites;
    const char* packs[][2] = {
        {"walls-v14", "100"}, {"v10-props", "90"}, {"southern-coast", "80"},
        {"indoor-furniture", "70"}, {"nature-vehicles", "60"}, {"central-north-props", "50"},
        {"shared-walls-tiles", "40"}, {"inventory-icons", "35"}, {"items", "30"},
        {"intrface", "28"}, {"icons", "27"}, {"misc", "26"}, {"backgrnd-16x9", "25"},
        {"critters", "20"}, {"worldmap", "15"},
    };
    std::unordered_map<std::string, int> ranks;
    for (const auto& pack : packs) ranks[pack[0]] = std::atoi(pack[1]);
    for (fs::directory_iterator packIt(root, error), packEnd; packIt != packEnd; packIt.increment(error)) {
        if (error || !packIt->is_directory()) continue;
        const std::string packName = packIt->path().filename().string();
        const auto ranked = ranks.find(packName);
        const int rank = ranked == ranks.end() ? 10 : ranked->second;
        const bool sheetPack = packName == "critters";
        for (fs::recursive_directory_iterator it(packIt->path(), error), end; it != end; it.increment(error)) {
            if (error || !it->is_regular_file()) continue;
            auto name = it->path().filename().string();
            for (char& c : name) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            if (name.size() < 5 || name.substr(name.size() - 4) != ".png") continue;
            std::string key = name.substr(0, name.size() - 4);
            bool sheet = sheetPack;
            if (key.size() > 6 && key.substr(key.size() - 6) == "_32bit") {
                key.resize(key.size() - 6);
                sheet = true;
            }
            auto found = sprites.find(key);
            if (found != sprites.end() && found->second.rank >= rank) continue;
            sprites[key] = {it->path().string(), sheet, rank};
        }
    }
    return sprites;
}
inline const png_decode::Image* imageFor(const std::string& key, bool& sheet)
{
    auto& sprites = index();
    auto found = sprites.find(key);
    if (found == sprites.end()) return nullptr;
    sheet = found->second.sheet;
    static std::unordered_map<std::string, png_decode::Image> cache;
    auto cached = cache.find(key);
    if (cached != cache.end()) return cached->second.w ? &cached->second : nullptr;
    if (cache.size() > 48) cache.clear();
    png_decode::Image image;
    if (!png_decode::load(found->second.path, image)) {
        cache[key] = {};
        return nullptr;
    }
    auto& stored = cache[key];
    stored = std::move(image);
    return &stored;
}
inline std::string artKey(int fid)
{
    const char* path = artBuildFilePath(fid);
    if (!path) return {};
    std::string name(path);
    const auto slash = name.find_last_of("/\\");
    if (slash != std::string::npos) name = name.substr(slash + 1);
    for (char& c : name) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    if (name.size() < 5 || name.substr(name.size() - 4) != ".frm") return {};
    name.resize(name.size() - 4);
    return name;
}
inline bool paint(int fid, Art* art, int rotation, int frame, int destX, int destY, const Rect& clip, int light)
{
    if (!art || !hd_character::enabled()) return false;
    const std::string key = artKey(fid);
    if (key.empty()) return false;
    bool sheet = false;
    const auto* image = imageFor(key, sheet);
    if (!image) return false;
    const int width = artGetWidth(art, frame, rotation);
    const int height = artGetHeight(art, frame, rotation);
    if (width < 1 || height < 1) return false;
    int srcX = 0, srcY = 0, cellW = image->w, cellH = image->h;
    if (sheet) {
        const int frames = artGetFrameCount(art);
        if (rotation < 0 || rotation > 5 || frames < 1 || frame < 0 || frame >= frames) return false;
        if (image->h % 6 || image->w % frames) return false;
        cellH = image->h / 6;
        cellW = image->w / frames;
        srcX = frame * cellW;
        srcY = rotation * cellH;
    }
    hd_character::overlay.putSampled(clip, destX, destY, width, height,
        image->rgba.data(), image->w, image->h, srcX, srcY, cellW, cellH, light);
    return true;
}
inline bool paintWindow(int window, const uint8_t* native, int pitch, int winW, int winH,
    int x, int y, int w, int h, int fid)
{
    if (!hd_character::enabled() || !native || pitch < winW || w < 1 || h < 1) return false;
    bool sheet = false;
    const std::string key = artKey(fid);
    if (key.empty()) return false;
    const auto* image = imageFor(key, sheet);
    if (!image || sheet) return false;
    std::vector<hd_ui::Pixel> pixels(static_cast<size_t>(w) * h);
    for (int row = 0; row < h; ++row) {
        const int sampleY = std::min(image->h - 1, row * image->h / h);
        for (int col = 0; col < w; ++col) {
            const int sampleX = std::min(image->w - 1, col * image->w / w);
            const uint8_t* q = image->rgba.data() + (static_cast<size_t>(sampleY) * image->w + sampleX) * 4;
            auto& pixel = pixels[static_cast<size_t>(row) * w + col];
            pixel.expected = native[(y + row) * pitch + x + col];
            for (int sample = 0; sample < 4; ++sample) {
                pixel.rgba[sample * 4] = q[0];
                pixel.rgba[sample * 4 + 1] = q[1];
                pixel.rgba[sample * 4 + 2] = q[2];
                pixel.rgba[sample * 4 + 3] = q[3] < 16 ? 0 : 255;
            }
        }
    }
    return hd_ui::put(window, winW, winH, x, y, w, h, pixels);
}
inline const png_decode::Image* travelMap()
{
    static png_decode::Image image;
    static bool tried = false;
    if (tried) return image.w ? &image : nullptr;
    tried = true;
    const char* paths[] = {
        "art-32bit/worldmap/wm_maine_base_1920x1080.png",
        "assets/art-32bit/worldmap/wm_maine_base_1920x1080.png",
        "../assets/art-32bit/worldmap/wm_maine_base_1920x1080.png",
        "../../assets/art-32bit/worldmap/wm_maine_base_1920x1080.png",
        "../../../assets/art-32bit/worldmap/wm_maine_base_1920x1080.png",
        "../../../../assets/art-32bit/worldmap/wm_maine_base_1920x1080.png",
    };
    for (const char* path : paths) {
        if (png_decode::load(path, image)) return &image;
    }
    return nullptr;
}
// Image-space pins for all 28 atlas towns, matched to the 1920x1080 Maine map.
inline bool townImagePin(int town, int& x, int& y)
{
    static constexpr int pins[][3] = {
        {0, 479, 826}, {1, 507, 828}, {2, 624, 783}, {3, 695, 710}, {4, 782, 719},
        {5, 837, 692}, {6, 858, 643}, {7, 912, 625}, {8, 782, 647}, {9, 980, 532},
        {10, 984, 738}, {11, 1370, 476}, {12, 532, 808}, {13, 575, 791}, {14, 720, 593},
        {15, 770, 509}, {16, 920, 431}, {17, 1122, 590}, {18, 990, 823}, {19, 1139, 895},
        {20, 1228, 911}, {21, 1387, 306}, {22, 587, 795},
        {23, 546, 801}, {24, 708, 777}, {25, 989, 874}, {26, 904, 677}, {27, 837, 827},
    };
    for (const auto& pin : pins) {
        if (pin[0] == town) { x = pin[1]; y = pin[2]; return true; }
    }
    return false;
}
inline bool fillLandMask(uint8_t* out, int cols, int rows, int cell, int worldW, int worldH)
{
    const auto* image = travelMap();
    if (!out || !image || cols < 1 || rows < 1 || cell < 1 || worldW < 1 || worldH < 1) return false;
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            int hits = 0;
            for (int sy : {2, 5, 8}) {
                for (int sx : {2, 5, 8}) {
                    const int wx = std::min(worldW - 1, col * cell + sx);
                    const int wy = std::min(worldH - 1, row * cell + sy);
                    const int ix = std::min(image->w - 1, wx * image->w / worldW);
                    const int iy = std::min(image->h - 1, wy * image->h / worldH);
                    const uint8_t* q = image->rgba.data() + (static_cast<size_t>(iy) * image->w + ix) * 4;
                    const int r = q[0], g = q[1], b = q[2];
                    if (q[3] > 128 && r + g + b >= 180 && !(b > r + 8 && b > g)) ++hits;
                }
            }
            out[row * cols + col] = hits ? 1 : 0;
        }
    }
    return true;
}
inline bool paintTravelMap(int window, const uint8_t* native, int pitch, int winW, int winH,
    int viewX, int viewY, int viewW, int viewH, int worldX, int worldY, int worldW, int worldH)
{
    const auto* image = travelMap();
    if (!image || !native || pitch < winW || viewW < 1 || viewH < 1 || worldW < 1 || worldH < 1) return false;
    std::vector<hd_ui::Pixel> pixels(static_cast<size_t>(viewW) * viewH);
    for (int y = 0; y < viewH; ++y) {
        const int sampleY = std::min(image->h - 1, (worldY + y) * image->h / worldH);
        for (int x = 0; x < viewW; ++x) {
            const int sampleX = std::min(image->w - 1, (worldX + x) * image->w / worldW);
            const uint8_t* q = image->rgba.data() + (static_cast<size_t>(sampleY) * image->w + sampleX) * 4;
            auto& pixel = pixels[static_cast<size_t>(y) * viewW + x];
            pixel.expected = native[(viewY + y) * pitch + viewX + x];
            for (int sample = 0; sample < 4; ++sample) {
                pixel.rgba[sample * 4] = q[0];
                pixel.rgba[sample * 4 + 1] = q[1];
                pixel.rgba[sample * 4 + 2] = q[2];
                pixel.rgba[sample * 4 + 3] = q[3] < 16 ? 0 : 255;
            }
        }
    }
    return hd_ui::put(window, winW, winH, viewX, viewY, viewW, viewH, pixels);
}
}