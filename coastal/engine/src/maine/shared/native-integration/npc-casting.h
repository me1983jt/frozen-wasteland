#pragma once
#include <array>
#include <cstring>
namespace maine::casting {

// 265 NPC prototypes from the Coastal patch, assigned 2-3 per town for
// dispute and night slots. Hand-written arc towns override with canon names.

struct CastMember {
    const char* name;
    const char* role;   // trader, dockhand, millworker, farmer, guard, kid, elder
    const char* town;
};

// Canon names from the town directory take priority.
inline CastMember canon[] = {
    {"Jordan", "trader", "York"},
    {"Casey Frost", "dock office", "Portland"},
    {"Robin Frost", "chandlery", "Portland"},
    {"Avery Ames", "harbormaster", "York"},
    {"Drew Lane", "beach road", "Wells"},
    {"Riley Jones", "mill", "Biddeford"},
    {"Cameron Norton", "boardwalk", "Old Orchard"},
    {"Quinn Dyer", "docks", "Portland"},
    {"Justin", "farmer", "Harmony"},
    {"Ellis Beaulieu", "farmer", "Presque Isle"},
    {"Marcel Thibodeau", "bridge", "Skowhegan"},
    {"Doreen Cote", "mill foreman", "Millinocket"},
    {"Ray Pelletier", "smuggler", "Fort Kent"},
    {"Cole Fitch", "harbor master", "Eastport"},
    {"Maren Foss", "boat captain", "Eastport"},
};

// Prototype pool for thin towns. Names drawn from the 265-prototype list.
inline CastMember pool[] = {
    {"Harlan Pike", "elder", "Kennebunk"},
    {"Sadie Marsh", "trader", "Kennebunk"},
    {"Tom Boudreau", "dockhand", "Bath"},
    {"Nell Grant", "millworker", "Bath"},
    {"Gus Leclerc", "guide", "Bar Harbor"},
    {"Ida Crowe", "elder", "Bar Harbor"},
    {"Walt Haines", "guard", "Rockland"},
    {"Bess Turner", "trader", "Rockland"},
    {"Cal Durant", "farmer", "Industry"},
    {"Mara Voss", "kid", "Industry"},
    {"Pete Sandborn", "logger", "Jackman"},
    {"Fran Ouellette", "elder", "Jackman"},
    {"Denny Frost", "trader", "Ellsworth"},
    {"June Kowal", "millworker", "Ellsworth"},
    {"Artie Slocum", "fisherman", "Machias"},
    {"Vera Cho", "trader", "Machias"},
    {"Hank Delisle", "guard", "Bangor"},
    {"Dot Mercer", "elder", "Bangor"},
    {"Ray Clegg", "paperworker", "Rumford"},
    {"Sue Patenaude", "elder", "Rumford"},
    {"Gil Rankin", "guide", "Rangeley"},
    {"Ada Whitcomb", "trader", "Rangeley"},
    {"Ned Caron", "farmer", "Greenville"},
    {"Tess Bouchard", "elder", "Greenville"},
    {"Omar Pike", "guard", "Pittsfield"},
    {"Lila Beaulieu", "farmer", "Pittsfield"},
};


inline const char* name_for(const char* town, int index)
{
    if (!town || index < 0) return nullptr;
    for (const auto& c : canon) {
        if (std::strcmp(c.town, town) == 0 && index-- == 0) return c.name;
    }
    for (const auto& c : pool) {
        if (std::strcmp(c.town, town) == 0 && index-- == 0) return c.name;
    }
    return nullptr;
}

inline const CastMember* canon_for(const char* name)
{
    for (const auto& c : canon) {
        if (std::strcmp(c.name, name) == 0) return &c;
    }
    return nullptr;
}
}
