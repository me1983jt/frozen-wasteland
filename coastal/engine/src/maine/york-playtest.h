#pragma once
namespace maine::york_playtest {
inline constexpr int area = 18;
inline constexpr int mainStreet = 153;
inline constexpr int village = 181;
inline constexpr int lastDistrict = 185;
inline constexpr bool isYork(int map) { return (map >= mainStreet && map <= 155) || (map >= village && map <= lastDistrict); }
inline constexpr int kitteryArea = 49;
inline constexpr int portlandArea = 19;
inline constexpr int wellsOgunquitArea = 58;
inline constexpr int biddefordArea = 59;
inline constexpr bool isKitteryDistrict(int map) { return map >= 204 && map <= 206; }
inline constexpr bool isPortlandDistrict(int map) { return map >= 219 && map <= 222; }
inline constexpr bool isWellsOgunquitDistrict(int map) { return map == 239 || map == 336; }
inline constexpr bool isBiddefordDistrict(int map) { return map == 293 || map == 294; }
inline constexpr bool isHarmonyDistrict(int map) { return map == 157 || map == 244; }
inline constexpr bool isLewistonDistrict(int map) { return map == 159 || (map >= 273 && map <= 276); }
inline constexpr bool isAugustaDistrict(int map) { return map == 160 || map == 341; }
inline constexpr bool isWatervilleDistrict(int map) { return map == 161 || (map >= 249 && map <= 251); }
inline constexpr bool isSkowheganDistrict(int map) { return map == 162 || map == 264 || map == 265; }
inline constexpr bool isGreenvilleDistrict(int map) { return map == 164 || (map >= 319 && map <= 322); }
inline constexpr bool isFortKentDistrict(int map) { return map == 176 || (map >= 303 && map <= 306); }
inline constexpr bool isNetworkTown(int map)
{
    return (map >= mainStreet && map <= 176) || isYork(map)
        || isKitteryDistrict(map) || isPortlandDistrict(map)
        || isWellsOgunquitDistrict(map) || isBiddefordDistrict(map) || map == 346 || map == 347
        || isHarmonyDistrict(map) || isLewistonDistrict(map) || isAugustaDistrict(map)
        || isWatervilleDistrict(map) || isSkowheganDistrict(map) || isGreenvilleDistrict(map)
        || isFortKentDistrict(map) || (map >= 348 && map <= 352);
}

template <typename MatchesEntrance>
int startingMap(MatchesEntrance matches)
{
    if (matches(village, "y1vill.map")) return village;
    if (matches(mainStreet, "junkent.map")) return mainStreet;
    return -1;
}
inline constexpr bool canExit(int map, bool combat) { return isNetworkTown(map) && !combat; }
inline constexpr bool showAtlas(int map, bool moving, bool car) { return isNetworkTown(map) && !moving && !car; }
}
