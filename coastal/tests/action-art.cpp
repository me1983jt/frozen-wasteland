#include "maine/action-art.h"
#include "maine/fallback-palette.h"

#include <array>
#include <cassert>
#include <vector>

int main()
{
    using namespace fallout;
    using namespace fallout::maine;
    const auto palette = makeFallbackPalette().lookup;
    const auto fid = [](int id) { return (OBJ_TYPE_INTERFACE << 24) | id; };

    assert(actionFrame(283).width == 0);
    assert(actionFrame(fid(500)).width == 0);
    for (int id : {0, 1, 249, 250, 251, 252, 253, 262, 263, 266, 282, 283, 284, 285, 286, 293, 301, 302, 434, 435}) {
        const auto frame = actionFrame(fid(id));
        assert(frame.width > 0 && frame.height > 0);
        std::vector<unsigned char> data(actionFrameSize(frame) + 2, 0xFF);
        writeActionArt(fid(id), frame, data.data() + 1, palette.data());
        assert(data.front() == 0xFF && data.back() == 0xFF);
        Art header;
        ArtFrame pixels;
        std::memcpy(&header, data.data() + 1, sizeof(header));
        std::memcpy(&pixels, data.data() + 1 + sizeof(header), sizeof(pixels));
        assert(header.frameCount == 1 && header.dataSize == static_cast<int>(sizeof(pixels)) + pixels.size);
        assert(pixels.width == frame.width && pixels.height == frame.height
            && pixels.size == pixels.width * pixels.height);
        if (!frame.label.empty()) {
            const auto begin = data.begin() + 1 + sizeof(header) + sizeof(pixels);
            assert(std::count(begin, data.end() - 1, 0) > 0);
            assert(std::count(begin, data.end() - 1, 0) < pixels.size / 2);
        }
    }
    const auto hand = actionFrame(fid(286));
    assert(hand.width == 31 && hand.height == 18);
    std::array<unsigned char, 31 * 18> glove{};
    paintActionFrame(286, hand, glove.data(), palette.data());
    assert(glove[0] == 0 && glove[31 + 1] != 0);
    const auto blank = actionFrame(fid(266));
    unsigned char clearPixel = 255;
    paintActionFrame(266, blank, &clearPixel, palette.data());
    assert(clearPixel == 0);

    const auto normal = actionFrame(fid(263));
    const auto selected = actionFrame(fid(262));
    std::array<unsigned char, 40 * 40> original{}, highlighted{};
    paintActionFrame(263, normal, original.data(), palette.data());
    paintActionFrame(262, selected, highlighted.data(), palette.data());
    assert(original != highlighted);
}
