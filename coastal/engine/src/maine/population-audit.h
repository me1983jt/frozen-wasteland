#pragma once
namespace maine::population {
inline constexpr int target(int map) {
 switch (map) {
 case 181: return 10;
 case 182: return 10;
 case 183: return 10;
 case 184: return 10;
 case 185: return 10;
 case 204: return 12;
 case 205: return 12;
 case 206: return 11;
 case 219: return 18;
 case 220: return 18;
 case 221: return 17;
 case 222: return 17;
 case 239: return 20;
 case 293: return 18;
 case 294: return 17;
 case 336: return 20;
 case 346: return 18;
 case 347: return 17;
 default: return 0;
 }
}
inline constexpr int deficit(int map, int existing) { return existing < target(map) ? target(map)-existing : 0; }
}
