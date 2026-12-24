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
inline constexpr bool isNetworkTown(int map)
{
    return (map >= mainStreet && map <= 176) || isYork(map)
        || isKitteryDistrict(map) || isPortlandDistrict(map)
        || isWellsOgunquitDistrict(map) || isBiddefordDistrict(map) || map == 346 || map == 347;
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
