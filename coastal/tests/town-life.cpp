#include "maine/town-life.h"
#include "maine/population-dialogue.h"
#include <cassert>
#include <set>
int main(){ using namespace maine::town_life; std::set<int> ids; for(auto r:residents){ assert(ids.insert(r.pid).second); assert(maine::population::greeting(r.pid)); assert(ambient(r.pid,900,0)); assert(ambient(r.pid,2300,0)); } assert(ids.size()==265); assert(!ambient(-1,900,0)); assert(!open(759)&&open(800)&&open(1759)&&!open(1800));
    constexpr int walker = 16777705;
    constexpr int merchant = 16777710;
    std::set<int> maps;
    for (const auto& street : streets) {
        assert(maps.insert(street.map).second);
        assert(district(street.map) == &street);
        assert(ambient(walker, 900, 0, &street) == street.morning);
        assert(ambient(walker, 1200, 0, &street) == street.afternoon);
        assert(ambient(walker, 1800, 0, &street) == street.evening);
        assert(destination(&street, 1659, walker) == street.workTile);
        assert(destination(&street, 1700, walker) == street.eveningTile);
        assert(destination(&street, 2100, walker) == -1);
        assert(destination(&street, 1200, merchant) == -1);
    }
    assert(district(244) == nullptr);
}

static_assert(sizeof(maine::town_life::streets) / sizeof(maine::town_life::streets[0]) == 18);
