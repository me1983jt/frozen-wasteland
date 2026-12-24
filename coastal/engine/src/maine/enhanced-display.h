#ifndef MAINE_ENHANCED_DISPLAY_H
#define MAINE_ENHANCED_DISPLAY_H
#include <cstdint>
#include <cstddef>
#include <limits>

namespace fallout { namespace maine {
// Bound the extra 32-bit texture to 16 MiB. Logical coordinates never change.
inline bool enhancedDisplaySize(int w, int h) {
    return w > 0 && h > 0 && w <= 2048 && h <= 2048 &&
        static_cast<std::int64_t>(w) * h <= 1048576;
}
// Scale2x: select only existing colors, never blend palette colors or blur text.
// Strides are in pixels; input/output must be separate non-overlapping buffers.
inline bool scaleDisplayRegion2x(const std::uint32_t* src, int w, int h, int srcStride,
                           std::uint32_t* dst, int dstStride,
                           int left, int topEdge, int right, int bottomEdge) {
    if (!src || !dst || !enhancedDisplaySize(w, h) || srcStride < w ||
        left < 0 || topEdge < 0 || right > w || bottomEdge > h ||
        left >= right || topEdge >= bottomEdge || dstStride < 2 * (right - left)) return false;
    for (int y = topEdge; y < bottomEdge; ++y) {
        const auto* row=src+static_cast<std::size_t>(y)*srcStride;
        const auto* above=y ? row-srcStride : row;
        const auto* below=y+1<h ? row+srcStride : row;
        auto* top=dst+static_cast<std::size_t>(2 * (y - topEdge)) * dstStride;
        auto* bottom=top+dstStride;
        for (int x = left; x < right; ++x) {
            auto e=row[x], b=above[x], d=row[x?x-1:x], f=row[x+1<w?x+1:x], h0=below[x];
            auto e0=e,e1=e,e2=e,e3=e;
            if (b!=h0 && d!=f) {
                if (d==b) e0=d;
                if (b==f) e1=f;
                if (d==h0) e2=d;
                if (h0==f) e3=f;
            }
            const int offset = 2 * (x - left);
            top[offset] = e0;
            top[offset + 1] = e1;
            bottom[offset] = e2;
            bottom[offset + 1] = e3;
        }
    }
    return true;
}
inline bool scaleDisplay2x(const std::uint32_t* src, int w, int h, int srcStride,
                           std::uint32_t* dst, int dstStride) {
    return scaleDisplayRegion2x(src, w, h, srcStride, dst, dstStride, 0, 0, w, h);
}
} }
#endif
