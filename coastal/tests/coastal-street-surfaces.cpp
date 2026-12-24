#include "maine/coastal-street-surfaces.h"

#include <cassert>

int main()
{
    using namespace maine::floor_library;
    using maine::coastal_streets::apply;
    using maine::coastal_streets::yorkFrontage;
    constexpr int ground = (16 << 10) | (15 << 5) | 14;
    assert(yorkFrontage(ground, 4, 60 * 1536, 49 * 1536 + 800, 5000, 10000, 42) != ground);
    assert(yorkFrontage(ground, 4, 54 * 1536, 49 * 1536 + 800, 5000, 10000, 42) == ground);
    assert(yorkFrontage(ground, 7, 60 * 1536, 45 * 1536 + 100, 5000, 10000, 42) != ground);
    assert(yorkFrontage(ground, 7, 60 * 1536, 46 * 1536, 5000, 10000, 42) == ground);
    const auto inFamily = [](int texture, int material) {
        return texture >= ranges[material][0] && texture < ranges[material][0] + ranges[material][1];
    };
    const Blend base = {variant(0, 0, 2289), -1, 0};
    const auto samples = [&](std::string_view map, int x, int y) {
        return apply(base, map, 0, false, 2289, x, y, 42, y * 100 + x);
    };

    for (const auto& district : maine::coastal_streets::districts) {
        bool changed = false;
        for (int y = 0; y < 100; ++y) {
            for (int x = 0; x < 100; ++x) {
                const auto result = samples(district.name, x, y);
                changed |= result.first != base.first || result.second != base.second;
            }
        }
        assert(changed);
    }

    using maine::coastal_streets::isCropBed;
    assert(isCropBed("y1vill.map", 0, false, 2289, 50, 56));
    assert(isCropBed("bid1", 0, false, 2289, 53, 56));
    assert(!isCropBed("p1port", 0, false, 2289, 53, 56));
    assert(!isCropBed("bid1", 0, true, 2289, 53, 56));
    assert(!isCropBed("bid1", 0, false, 18, 53, 56));
    const auto apron = samples("y1vill.map", 62, 46);
    assert(inFamily(apron.second, 7) && apron.weight > 0);
    assert(inFamily(samples("y1vill.map", 53, 50).first, 5));
    assert(inFamily(samples("p1port.map", 70, 50).first, 7));
    assert(inFamily(samples("p2cong.map", 70, 47).first, 5));
    assert(inFamily(samples("p1port.map", 51, 67).first, 2));
    assert(inFamily(samples("p2cong.map", 51, 67).first, 5));

    const auto border = samples("p1port.map", 70, 53);
    assert(border.first == base.first && border.weight == 96 && inFamily(border.second, 7));
    const auto outside = samples("p1port.map", 20, 20);
    assert(outside.first == base.first && outside.second == base.second);
    assert(samples("unknown.map", 70, 50).first == base.first);
    assert(apply(base, "p1port.map", 1, false, 2289, 70, 50, 42, 5070).first == base.first);
    assert(apply(base, "p1port.map", 0, true, 2289, 70, 50, 42, 5070).first == base.first);
    assert(apply(base, "p1port.map", 0, false, 2, 70, 50, 42, 5070).first == base.first);
}
