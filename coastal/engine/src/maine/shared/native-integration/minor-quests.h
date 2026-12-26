#pragma once
#include "quest-generator.h"
#include "npc-casting.h"
#include <cstring>
namespace maine::minor {

// One row per town. Twelve slots. Nouns tied to the town's real trade.
// Arc towns (York, Portland, Harmony, etc.) use canon lines from story-script.h
// and override here with nullptr where the generator should not fire.

struct TownRow {
    const char* town;
    maine::quests::TownType type;
    maine::quests::NounPool nouns;
    bool is_arc_town; // true = hand-written lines override generator
};

inline TownRow towns[] = {
    {"York", maine::quests::TownType::Fishing, {maine::quests::TownType::Fishing,
        "harbor bell rope", "lobsterman's skiff", "bait seller", "fuel dock", "pier", "shed behind the cannery", "a kid on the flats", "squall", "bell repair", "boardwalk at low water", "harbormaster", "breakwater", "fish fry on the pier", "flats as the tide comes in", "Avery"}, true},
    {"Kittery", maine::quests::TownType::Ship, {maine::quests::TownType::Ship,
        "yard crane cable", "yard worker who walked north", "crane operator", "yard boss", "dry dock", "office after dark", "a guard", "nor'easter", "crane job", "old hull under tarps", "yard office", "launch ramp", "yard cookout", "someone on the ice", "Blair"}, false},
    {"Wells", maine::quests::TownType::Fishing, {maine::quests::TownType::Fishing,
        "beach road gate", "Drew's missing dog", "Drew Lane", "tide warden", "dune shack", "lantern on the flats", "a shell collector", "coastal storm", "gate repair", "buried under the boardwalk", "tide office", "jetty", "clam bake", "someone in the marsh", "Drew"}, false},
    {"Biddeford", maine::quests::TownType::Mill, {maine::quests::TownType::Mill,
        "mill gear teeth", "a runner who didn't return", "Riley Jones", "fuel broker", "mill floor", "boiler room at night", "a shift worker", "ice storm", "mill job", "under the mill race", "mill office", "loading dock", "mill supper", "someone in the tailrace", "Riley"}, true},
    {"Old Orchard", maine::quests::TownType::Resort, {maine::quests::TownType::Resort,
        "boardwalk plank", "a summer kid who stayed", "Cameron Norton", "rink vendor", "pier", "casino basement", "a night watchman", "lake-effect snow", "boardwalk job", "under the pavilion", "town office", "amusement pier", "midwinter dance", "someone on the ice", "Cameron"}, true},
    {"Portland", maine::quests::TownType::Ship, {maine::quests::TownType::Ship,
        "dock crane hook", "Casey Frost's missing ledger page", "Casey Frost", "Robin Frost", "dry dock", "warehouse after dark", "a dockhand", "harbor fog", "dock job", "under the fish pier", "dock office", "container yard", "dockworkers' supper", "someone in the hold", "Quinn"}, true},
    {"Kennebunk", maine::quests::TownType::Ship, {maine::quests::TownType::Ship,
        "ship hull timber", "a shipwright's apprentice", "Harlan Pike", "Sadie Marsh", "old hull", "ship house at night", "a neighbor", "river ice", "hull salvage", "under the Wedding Cake House", "selectmen", "river landing", "shipwrights' feast", "someone on the Mousam", "Harlan"}, false},
    {"Bath", maine::quests::TownType::Ship, {maine::quests::TownType::Ship,
        "dry dock plate", "Tom Boudreau's rival crew", "Tom Boudreau", "Nell Grant", "flooded dock", "crane shed at night", "a welder", "hull fire risk", "steel claim", "under dry dock 3", "BIW office", "ship way", "yard barbecue", "someone in the hull", "Nell"}, false},
    {"Brunswick", maine::quests::TownType::Paper, {maine::quests::TownType::Paper,
        "paper mill bearing", "a student who didn't come back", "campus grounds", "library", "mill basement", "a professor", "ice on the river", "bearing job", "under the chapel", "college office", "quad", "faculty dinner", "someone on the quad", "campus"}, false},
    {"Augusta", maine::quests::TownType::Unknown, {maine::quests::TownType::Unknown,
        "statehouse boiler", "a clerk who vanished", "two department heads", "budget", "sub-basement", "a night janitor", "blizzard", "boiler job", "under the annex", "governor's office", "blaine house", "inaugural supper", "someone in the tunnel", "clerk"}, false},
    {"Waterville", maine::quests::TownType::Mill, {maine::quests::TownType::Mill,
        "mill drive belt", "a rail worker", "two mill owners", "spindle oil", "mill tower", "a security guard", "freeze", "belt job", "under the trestle", "mill office", "rail yard", "mill picnic", "someone on the siding", "owner"}, false},
    {"Skowhegan", maine::quests::TownType::Wool, {maine::quests::TownType::Wool,
        "wool carding machine", "Marcel's missing ferry plank", "Marcel Thibodeau", "a Fur and Mask guard", "bridge", "ferry house at night", "a deckhand", "ice on the Kennebec", "ferry job", "under the bridge", "mill office", "landing", "bridge supper", "someone in the gorge", "Marcel"}, false},
    {"Pittsfield", maine::quests::TownType::Wool, {maine::quests::TownType::Wool,
        "water tower pump", "Lila Beaulieu's missing field hand", "Lila Beaulieu", "Omar Pike", "tower", "cellar at night", "a farm kid", "freeze", "tower job", "under the tower", "farm office", "orchard", "harvest supper", "someone in the field", "Lila"}, false},
    {"Harmony", maine::quests::TownType::Farm, {maine::quests::TownType::Farm,
        "barn door hinge", "Justin's missing tube", "Justin", "Cyndal", "root cellar", "barn at night", "Sarah", "deep cold", "farm job", "under the floorboards", "farm office", "smokehouse", "farm supper", "someone in the orchard", "Justin"}, true},
    {"Industry", maine::quests::TownType::Farm, {maine::quests::TownType::Farm,
        "seed cellar lock", "Cal Durant's missing map", "Cal Durant", "Mara Voss", "root cellar", "shed at night", "a farm kid", "freeze", "seed job", "under the barn", "farm office", "field", "seed supper", "someone in the drift", "Cal"}, false},
    {"Greenville", maine::quests::TownType::Unknown, {maine::quests::TownType::Unknown,
        "floatplane fuel pump", "Ned Caron's missing passenger", "Ned Caron", "Tess Bouchard", "dock", "hangar at night", "a pilot", "lake ice", "plane job", "under the dock", "outfitter office", "marina", "lake supper", "someone on the ice", "Ned"}, false},
    {"Millinocket", maine::quests::TownType::Paper, {maine::quests::TownType::Paper,
        "boiler parts", "a supply runner who didn't return", "Doreen Cote", "a logger", "mill floor", "boiler room at night", "a shift worker", "scrap wood shortage", "boiler job", "under the chip pile", "mill office", "wood yard", "mill supper", "someone in the yard", "Doreen"}, false},
    {"Presque Isle", maine::quests::TownType::Farm, {maine::quests::TownType::Farm,
        "seed stock", "Ellis Beaulieu's missing field hand", "Ellis Beaulieu", "a seed buyer", "root cellar", "barn at night", "a farm kid", "freeze", "seed job", "under the potato barn", "farm office", "field", "harvest supper", "someone in the drift", "Ellis"}, false},
    {"Fort Kent", maine::quests::TownType::Border, {maine::quests::TownType::Border,
        "checkpoint gate", "Ray Pelletier's missing contact", "Ray Pelletier", "a border guard", "crossing", "warehouse at night", "a smuggler", "deep snow", "crossing job", "under the checkpoint", "border office", "bridge", "border supper", "someone on the line", "Ray"}, false},
    {"Eastport", maine::quests::TownType::Sardine, {maine::quests::TownType::Sardine,
        "harbor crane cable", "Maren Foss's missing boat", "Cole Fitch", "Maren Foss", "cannery", "cold storage at night", "a deckhand", "offshore storm", "boat job", "under the dock", "harbor office", "fish pier", "fishermen's supper", "someone in the hold", "Cole"}, false},
    {"Bangor", maine::quests::TownType::Paper, {maine::quests::TownType::Paper,
        "press bearing", "Hank Delisle's missing runner", "Hank Delisle", "Dot Mercer", "mill floor", "press room at night", "a pressman", "Penobscot ice", "press job", "under the mill", "mill office", "lumber yard", "mill supper", "someone in the flume", "Hank"}, false},
    {"Rumford", maine::quests::TownType::Paper, {maine::quests::TownType::Paper,
        "pulp grinder parts", "Ray Clegg's missing shipment", "Ray Clegg", "Sue Patenaude", "mill floor", "grinder room at night", "a millworker", "river ice", "grinder job", "under the headbox", "mill office", "wood yard", "mill supper", "someone in the sewer", "Ray"}, false},
    {"Rangeley", maine::quests::TownType::Unknown, {maine::quests::TownType::Unknown,
        "ice fishing rig", "Gil Rankin's missing guest", "Gil Rankin", "Ada Whitcomb", "dock", "cabin at night", "a guide", "lake ice", "rig job", "under the dock", "outfitter office", "marina", "guide supper", "someone on the lake", "Gil"}, false},
    {"Jackman", maine::quests::TownType::Border, {maine::quests::TownType::Border,
        "border trail marker", "Pete Sandborn's missing load", "Pete Sandborn", "Fran Ouellette", "crossing", "cabin at night", "a trapper", "deep snow", "trail job", "under the bridge", "border office", "road", "trappers' supper", "someone on the trail", "Pete"}, false},
    {"Ellsworth", maine::quests::TownType::Unknown, {maine::quests::TownType::Unknown,
        "union river gate", "Denny Frost's missing stave", "Denny Frost", "June Kowal", "mill", "warehouse at night", "a barrel maker", "river ice", "stave job", "under the falls", "town office", "river landing", "barrel supper", "someone in the flume", "Denny"}, false},
    {"Machias", maine::quests::TownType::Sardine, {maine::quests::TownType::Sardine,
        "cannery boiler", "Artie Slocum's missing net", "Artie Slocum", "Vera Cho", "cannery floor", "smokehouse at night", "a canner", "coastal storm", "net job", "under the pier", "cannery office", "fish pier", "canners' supper", "someone in the smokehouse", "Artie"}, false},
    {"Rockland", maine::quests::TownType::Lime, {maine::quests::TownType::Lime,
        "kiln door", "Walt Haines's missing lime cart", "Walt Haines", "Bess Turner", "kiln", "cart shed at night", "a kiln worker", "harbor fog", "kiln job", "under the kiln", "harbor office", "lime yard", "kiln supper", "someone in the pit", "Walt"}, false},
    {"Bar Harbor", maine::quests::TownType::Resort, {maine::quests::TownType::Resort,
        "carriage road gate", "Gus Leclerc's missing guest", "Gus Leclerc", "Ida Crowe", "burned cottage", "cottage at night", "a looter", "island storm", "road job", "under the carriage road", "park office", "village green", "resort supper", "someone on the carriage road", "Gus"}, false},
};

inline int town_count() { return sizeof(towns) / sizeof(towns[0]); }

inline const TownRow* row(const char* town)
{
    for (const auto& t : towns) {
        if (std::strcmp(t.town, town) == 0) return &t;
    }
    return nullptr;
}
}
