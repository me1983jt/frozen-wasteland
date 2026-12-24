#include "maine/floor-library.h"
#include <cassert>
int main() {
    using namespace maine::floor_library;
    for (int material : {4,5}) {
        const auto start=terrainBlend(material,18,false,false,0,0,42,0,0);
        assert(start.first!=start.second);
        bool varied=false;
        for (unsigned x=1;x<100;++x) {
            auto current=terrainBlend(material,18,false,false,x,0,42,0,x);
            auto prev=terrainBlend(material,18,false,false,x-1,0,42,0,x-1);
            varied|=current.weight!=start.weight;
            assert(current.first==start.first && current.second==start.second);
            assert(current.weight-prev.weight<=37 && prev.weight-current.weight<=37);
        }
        assert(varied);
    }
    const auto shoulder=terrainBlend(2,100,false,true,10,10,42,0,1010);
    assert(shoulder.first==variant(2,1010,100));
    assert(shoulder.second==variant(4,0,18));
    assert(shoulder.weight>=24 && shoulder.weight<=75);
    int snow = 0;
    int asphalt = 0;
    for (unsigned y = 0; y < 30; ++y) {
        for (unsigned x = 0; x < 30; ++x) {
            const auto base = terrainBlend(4, 18, false, false, x, y, 42, 0, y * 100 + x);
            const auto finish = winterPavement(base, 18, x, y, 42);
            assert(finish.first == base.first);
            assert(finish.weight >= 0 && finish.weight <= 255);
            snow += finish.second >= ranges[1][0] && finish.second < ranges[1][0] + ranges[1][1];
            asphalt += finish.second >= ranges[4][0] && finish.second < ranges[4][0] + ranges[4][1];
        }
    }
    assert(snow > 0 && asphalt > 0);
    for (const auto name : {"k1yard.map", "k2town.map", "k3rtext.map", "p1port.map",
             "p2cong.map", "p3west.map", "p4east.map", "bid1.map", "bid2.map",
             "wells1.map", "og1.map", "oob1.map", "oob2.map"}) {
        assert(southernCoastDistrict(name));
        bool snowyRoad = false;
        for (unsigned y = 0; y < 30; ++y) {
            for (unsigned x = 0; x < 30; ++x) {
                const auto base = terrainBlend(4, 18, false, false, x, y, 42, 0, y * 100 + x);
                const auto finish = coastalPavement(base, name, 4, 18, x, y, 42);
                snowyRoad |= finish.weight > 0 && finish.second >= ranges[1][0]
                    && finish.second < ranges[1][0] + ranges[1][1];
            }
        }
        assert(snowyRoad);
    }
    assert(!southernCoastDistrict("p1interior.map"));
    assert(!southernCoastDistrict("mainefarm.map"));
    for (const auto name : {"k1yard.map", "p1port.map", "oob1.map"}) {
        const int material = name[0] == 'k' ? 4 : name[0] == 'p' ? 5 : 7;
        bool varied = false;
        for (unsigned x = 0; x < 100; ++x) {
            const auto base = terrainBlend(material, 18, false, false, x, 0, 42, 0, x);
            const auto finish = coastalPavement(base, name, material, 18, x, 0, 42);
            assert(finish.first == base.first);
            assert(finish.weight >= 0 && finish.weight <= 255);
            varied |= finish.second != base.second;
        }
        assert(varied);
    }
}
