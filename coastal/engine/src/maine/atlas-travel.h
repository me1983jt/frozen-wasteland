#pragma once
#include "field-ui.h"
#include "york-playtest.h"
namespace maine::atlas_travel {
using Rect=field_ui::Rect;
inline constexpr int width=600,height=420,area=18, yorkIndex=1;
inline constexpr Rect artView{12,40,396,272},geoView{84,41,252,270};
inline constexpr Rect artTab{12,320,125,24},geoTab{144,320,125,24},close{468,378,120,29},travel{12,378,145,29},portlandTravel{162,378,145,29},harmonyTravel{312,378,145,29};
inline constexpr bool isYorkMap(int id){return york_playtest::isYork(id);}
inline constexpr int areas[]={49,18,19,50,51,52,53,17,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73};
inline constexpr int firstMaps[]={158,153,156,159,160,161,162,157,163,164,165,166,167,168,169,170,171,172,173,174,175,176,346,348,349,350,351,352};
inline constexpr int townCount=28, areaCount=74;
inline constexpr int areaForIndex(int i){return i>=0&&i<townCount?areas[i]:-1;}
inline constexpr bool isLinkedMap(int index, int map)
{
    int areaId = areaForIndex(index);
    if (areaId < 0) return false;
    return map == firstMaps[index]
        || (areaId == york_playtest::area && isYorkMap(map))
        || (areaId == york_playtest::kitteryArea && york_playtest::isKitteryDistrict(map))
        || (areaId == york_playtest::portlandArea && york_playtest::isPortlandDistrict(map))
        || (areaId == york_playtest::wellsOgunquitArea && york_playtest::isWellsOgunquitDistrict(map))
        || (areaId == 68 && map == 347)
        || (areaId == york_playtest::biddefordArea && york_playtest::isBiddefordDistrict(map))
        || (areaId == 17 && york_playtest::isHarmonyDistrict(map))
        || (areaId == 50 && york_playtest::isLewistonDistrict(map))
        || (areaId == 51 && york_playtest::isAugustaDistrict(map))
        || (areaId == 52 && york_playtest::isWatervilleDistrict(map))
        || (areaId == 53 && york_playtest::isSkowheganDistrict(map))
        || (areaId == 55 && york_playtest::isGreenvilleDistrict(map))
        || (areaId == 67 && york_playtest::isFortKentDistrict(map))
        || (areaId == 69 && map == 348)
        || (areaId == 70 && map == 349)
        || (areaId == 71 && map == 350)
        || (areaId == 72 && map == 351)
        || (areaId == 73 && map == 352);
}
inline constexpr int areaMessage(int id){return id>=49?20000+id:1500+id;}
inline constexpr bool canTravel(bool known,bool current,bool verified,bool moving,bool car){return known&&!current&&verified&&!moving&&!car;}
inline constexpr bool inBounds(int x,int y,int w,int h){return x>=0&&y>=0&&x<w&&y<h;}
inline constexpr Rect yorkMarker(int x,int y){return {geoView.x+x-6,geoView.y+y-6,13,13};}
}
