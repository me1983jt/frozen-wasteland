#pragma once
#include "maine/hd-ui.h"
#include "maine/material-ui.h"
#include <algorithm>
#include <cstdio>
#include <string_view>
#ifdef __ANDROID__
#include <SDL_rwops.h>
#endif
namespace maine::true_color_ui {
struct RGB { uint8_t r,g,b; };
inline constexpr RGB olive{80,88,61}, steel{48,56,59}, rust{136,81,55}, wood{105,81,60}, ivory{228,217,187}, amber{198,161,93};
inline RGB shade(RGB c,int delta) {
 return {uint8_t(std::clamp(int(c.r)+delta,0,255)),uint8_t(std::clamp(int(c.g)+delta,0,255)),uint8_t(std::clamp(int(c.b)+delta,0,255))};
}
// Register decoded 2x RGBA artwork without palette quantization.
inline bool artwork(int owner,int ww,int wh,int x,int y,int w,int h,
 const uint8_t* native,int pitch,const std::vector<uint8_t>& rgba) {
 std::vector<hd_ui::Pixel> pixels;
 return hd_ui::capture(rgba,w,h,native,pitch,pixels)
     && hd_ui::put(owner,ww,wh,x,y,w,h,pixels);
}
// Raw RGBA asset format: tightly packed 2x logical dimensions, no header.
// The caller supplies logical dimensions and decoded bytes.
inline bool rawArtwork(int owner,int ww,int wh,int x,int y,int w,int h,
 const uint8_t* native,int pitch,const uint8_t* bytes,size_t count) {
 if(!bytes||w<1||h<1||w>1024||h>768||count!=size_t(w)*h*16)return false;
 return artwork(owner,ww,wh,x,y,w,h,native,pitch,
     std::vector<uint8_t>(bytes,bytes+count));
}
// Paint the shared Maine face at the original asset resolution. Insets
// and hit targets remain in logical coordinates.
inline bool paintMaineFace(std::string_view path, std::vector<uint8_t>& bytes)
{
    const auto name = path.substr(path.rfind('/') + 1);
    if (path.find("maine/art/ui/") == path.npos) return false;
    int w = 0, h = 0;
    const bool control = path.find("/controls/") != path.npos;
    if (control) {
        w = name.find("icon-") == 0 ? 80 : 320;
        h = 80;
    } else {
        struct Size { std::string_view name; int width, height; };
        constexpr Size surfaces[] = {
            {"window.rgba",640,420}, {"modal.rgba",520,272},
            {"vitals.rgba",300,148}, {"equipment.rgba",152,108},
            {"activity-log.rgba",400,120}, {"conditions.rgba",160,104},
            {"context-action.rgba",144,108}, {"companion.rgba",128,132},
            {"minimap.rgba",250,212}, {"main-menu.rgba",1280,960},
            {"field-skills.rgba",828,564},
        };
        for (const auto& surface : surfaces)
            if (surface.name == name) { w = surface.width; h = surface.height; break; }
    }
    if (w == 0 || bytes.size() != size_t(w) * h * 4) return false;
    const bool pressed = name.find("pressed") != name.npos;
    const bool selected = name.find("selected") != name.npos;
    const bool disabled = name.find("disabled") != name.npos;
    const int chamfer = control ? 12 : 17;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int dx = std::min(x, w - 1 - x);
            const int dy = std::min(y, h - 1 - y);
            const int edge = std::min({dx, dy, (dx + dy - chamfer) * 2 / 3});
            const unsigned noise = material_ui::hash(x, y);
            const int grain = (material_ui::weathering(x, y, 13) - 128) / 23 + int(noise % 7) - 3;
            RGB color = shade(selected ? RGB{55,36,22} : RGB{29,24,19},
                grain + 8 - 12 * y / h - (pressed ? 6 : 0));
            if (edge < 2) color = {17,12,9};
            else if (edge < 5) color = shade({140,89,49}, grain + (y < h / 2 ? 24 : -20));
            else if (edge < 9) color = shade({74,43,25}, grain + int(noise % 15));
            else if (edge == 9) color = shade(selected ? RGB{211,135,49} : RGB{101,66,40}, grain);
            else if (edge < 13) color = shade({24,18,14}, grain);
            const int studX = dx - 9, studY = dy - 12;
            if (studX * studX + studY * studY < 10 && edge >= 2)
                color = shade({131,98,63}, studX + studY < 0 ? 45 : -34);
            if (disabled) color = shade(color, -10);
            const auto at = (size_t(y) * w + x) * 4;
            bytes[at] = color.r;
            bytes[at + 1] = color.g;
            bytes[at + 2] = color.b;
            bytes[at + 3] = 255;
        }
    }
    return true;
}

// On Android SDL opens either a loose file or the same relative APK asset.
inline bool readArtwork(const char* path, std::vector<uint8_t>& bytes)
{
    if (paintMaineFace(path, bytes)) return true;
#ifdef __ANDROID__
    auto* file = SDL_RWFromFile(path, "rb");
    if (!file) return false;
    const bool valid = SDL_RWsize(file) == static_cast<Sint64>(bytes.size())
        && SDL_RWread(file, bytes.data(), 1, bytes.size()) == bytes.size();
    SDL_RWclose(file);
#else
    auto* file = std::fopen(path, "rb");
    if (!file) return false;
    const auto count = std::fread(bytes.data(), 1, bytes.size(), file);
    const bool valid = count == bytes.size() && std::fgetc(file) == EOF && !std::ferror(file);
    std::fclose(file);
#endif
    return valid;
}

// A zero in the logical mask reserves all four physical samples for native UI.
inline bool loadArtwork(int owner, int ww, int wh, int x, int y, int w, int h,
    const uint8_t* native, int pitch, const char* path, const uint8_t* mask = nullptr,
    int sourceWidth = 0, int sourceHeight = 0)
{
    if (!sourceWidth) sourceWidth = w;
    if (!sourceHeight) sourceHeight = h;
    if (!path || !native || w < 1 || h < 1 || w > 1024 || h > 768 || pitch < w
        || sourceWidth < 1 || sourceHeight < 1 || sourceWidth > 1024 || sourceHeight > 768) {
        return false;
    }

    std::vector<uint8_t> rgba(size_t(sourceWidth) * sourceHeight * 16);
    if (!readArtwork(path, rgba)) return false;

    if (sourceWidth != w || sourceHeight != h) {
        std::vector<uint8_t> resized(size_t(w) * h * 16);
        for (int row = 0; row < h * 2; ++row) {
            for (int col = 0; col < w * 2; ++col) {
                const size_t from = (size_t(row * sourceHeight / h) * sourceWidth * 2
                    + col * sourceWidth / w) * 4;
                std::copy_n(rgba.data() + from, 4, resized.data() + (size_t(row) * w * 2 + col) * 4);
            }
        }
        rgba.swap(resized);
    }

    if (mask) {
        for (int row = 0; row < h * 2; ++row) {
            for (int col = 0; col < w * 2; ++col) {
                if (!mask[size_t(row / 2) * w + col / 2]) {
                    rgba[(size_t(row) * w * 2 + col) * 4 + 3] = 0;
                }
            }
        }
    }

    return artwork(owner, ww, wh, x, y, w, h, native, pitch, rgba);
}
// Generate a true-color material layer with a native indexed fallback.
// Caller supplies the final native background before drawing text/buttons.
inline bool panel(int owner,int ww,int wh,int x,int y,int w,int h,const uint8_t* native,int pitch,RGB base,bool pressed=false,const uint8_t* mask=nullptr) {
 if(!native||w<2||h<2||w>1024||h>768||pitch<w||ww<1||wh<1||ww>1024||wh>768||x<0||y<0||w>ww-x||h>wh-y)return false;
 std::vector<uint8_t> rgba(size_t(w)*h*16);
 for(int j=0;j<h*2;++j)for(int i=0;i<w*2;++i){
  int edge=std::min({i,j,w*2-1-i,h*2-1-j});
  int grain=material_ui::weathering(i,j,12)-128;
  int light=pressed?-12:8;
  light+=grain/12+int(material_ui::hash(i,j)%5)-2;
  light+=edge<2?-35:edge<5?(j<h?22:-22):0;
  RGB c=shade(base,light);
  size_t k=(size_t(j)*w*2+i)*4;
  rgba[k]=c.r;rgba[k+1]=c.g;rgba[k+2]=c.b;rgba[k+3]=mask && !mask[size_t(j/2)*w+i/2] ? 0 : 255;
 }
 std::vector<hd_ui::Pixel> pixels;
 return hd_ui::capture(rgba,w,h,native,pitch,pixels)&&hd_ui::put(owner,ww,wh,x,y,w,h,pixels);
}
}
