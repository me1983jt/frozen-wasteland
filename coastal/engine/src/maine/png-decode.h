#pragma once
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
#include <zlib.h>
namespace maine::png_decode {
struct Image { int w = 0, h = 0; std::vector<uint8_t> rgba; };
inline int paeth(int a, int b, int c)
{
    const int p = a + b - c;
    const int pa = p > a ? p - a : a - p;
    const int pb = p > b ? p - b : b - p;
    const int pc = p > c ? p - c : c - p;
    if (pa <= pb && pa <= pc) return a;
    return pb <= pc ? b : c;
}
inline bool load(const std::string& path, Image& out)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), {});
    if (data.size() < 8 || data.size() > 12u * 1024 * 1024) return false;
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    if (!std::equal(sig, sig + 8, data.begin())) return false;
    int w = 0, h = 0, depth = 0, color = 0, interlace = 0;
    std::vector<uint8_t> idat, palette, trns;
    for (size_t i = 8; i + 12 <= data.size();) {
        const uint32_t n = (uint32_t(data[i]) << 24) | (uint32_t(data[i + 1]) << 16) | (uint32_t(data[i + 2]) << 8) | data[i + 3];
        if (i + 12 + n > data.size()) return false;
        const uint8_t* type = data.data() + i + 4;
        const uint8_t* chunk = data.data() + i + 8;
        if (std::equal(type, type + 4, "IHDR")) {
            if (n != 13) return false;
            w = (chunk[0] << 24) | (chunk[1] << 16) | (chunk[2] << 8) | chunk[3];
            h = (chunk[4] << 24) | (chunk[5] << 16) | (chunk[6] << 8) | chunk[7];
            depth = chunk[8];
            color = chunk[9];
            interlace = chunk[12];
        } else if (std::equal(type, type + 4, "IDAT")) {
            idat.insert(idat.end(), chunk, chunk + n);
        } else if (std::equal(type, type + 4, "PLTE")) {
            palette.assign(chunk, chunk + n);
        } else if (std::equal(type, type + 4, "tRNS")) {
            trns.assign(chunk, chunk + n);
        }
        i += 12 + n;
    }
    if (w < 1 || h < 1 || w > 4096 || h > 4096 || depth != 8 || interlace != 0 || idat.empty()) return false;
    const int channels = color == 6 ? 4 : color == 2 ? 3 : color == 4 ? 2 : 1;
    if (color == 3 && (palette.size() < 3 || palette.size() % 3)) return false;
    const size_t row = size_t(w) * channels;
    const size_t rawSize = (row + 1) * h;
    if (rawSize > 32u * 1024 * 1024) return false;
    std::vector<uint8_t> raw(rawSize);
    z_stream stream{};
    if (inflateInit(&stream) != Z_OK) return false;
    stream.next_in = idat.data();
    stream.avail_in = static_cast<uInt>(idat.size());
    stream.next_out = raw.data();
    stream.avail_out = static_cast<uInt>(raw.size());
    const int z = inflate(&stream, Z_FINISH);
    inflateEnd(&stream);
    if (z != Z_STREAM_END || stream.total_out != rawSize) return false;
    std::vector<uint8_t> plain(row * h);
    for (int y = 0; y < h; ++y) {
        const int filter = raw[y * (row + 1)];
        const uint8_t* src = raw.data() + y * (row + 1) + 1;
        uint8_t* dst = plain.data() + y * row;
        const uint8_t* prev = y ? dst - row : nullptr;
        if (filter > 4) return false;
        for (size_t x = 0; x < row; ++x) {
            const int a = x >= size_t(channels) ? dst[x - channels] : 0;
            const int b = prev ? prev[x] : 0;
            const int c = prev && x >= size_t(channels) ? prev[x - channels] : 0;
            int value = src[x];
            if (filter == 1) value += a;
            else if (filter == 2) value += b;
            else if (filter == 3) value += (a + b) / 2;
            else if (filter == 4) value += paeth(a, b, c);
            dst[x] = static_cast<uint8_t>(value);
        }
    }
    out.w = w;
    out.h = h;
    out.rgba.assign(size_t(w) * h * 4, 255);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            uint8_t* px = out.rgba.data() + (size_t(y) * w + x) * 4;
            const uint8_t* s = plain.data() + (size_t(y) * w + x) * channels;
            if (color == 6) {
                px[0] = s[0]; px[1] = s[1]; px[2] = s[2]; px[3] = s[3];
            } else if (color == 2) {
                px[0] = s[0]; px[1] = s[1]; px[2] = s[2];
            } else if (color == 4) {
                px[0] = px[1] = px[2] = s[0]; px[3] = s[1];
            } else if (color == 0) {
                px[0] = px[1] = px[2] = s[0];
            } else {
                const int index = s[0];
                if (index * 3 + 2 >= static_cast<int>(palette.size())) return false;
                px[0] = palette[index * 3];
                px[1] = palette[index * 3 + 1];
                px[2] = palette[index * 3 + 2];
                px[3] = index < static_cast<int>(trns.size()) ? trns[index] : 255;
            }
        }
    }
    return true;
}
}