#pragma once
#include <cstring>
namespace maine::story {
// Spoken lines for the playable winter. Add a later chapter by appending a
// Beat list and one row in chapters[], then advance its step from talk the
// way Harmony Farm does. Do not start that chapter before the one ahead of it.
struct Beat {
    const char* say;
    const char* journal;
    const char* done;
    const char* miss;
};
struct Chapter {
    const char* id;
    const char* title;
    int order;
    const Beat* beats;
    int count;
};

inline constexpr Beat delivery[] = {
    {"Cart's late and the road's a sheet of ice. Find Quinn before York picks a damn side.",
        "The cart is late. Quinn Ames is at the York road exit.",
        "Crate's dry. Shop's open. Try not to lose the next one.",
        "Crate's still in the ditch. I'm not walking out there."},
    {"Axle snapped. The load's in the ditch, and I'm not hauling it on my back.",
        "Bring a dry crate from the broken cart back to Jordan.",
        "Dry enough. Here's scrap. I'll send another cart. God help it.",
        "That crate's soaked. Bring one that isn't a brick of ice."},
};
inline constexpr Beat coast[] = {
    {"York keeps the boats, whether we like the bastards or not. Who holds the harbors?",
        "York is first. Ask who keeps the harbors.",
        nullptr, nullptr},
    {"Wells and Ogunquit share one frozen road. Who gets to pretend it's theirs?",
        "Wells and Ogunquit are next. Ask who holds the beach road.",
        nullptr, nullptr},
    {"The mill won't turn for two bosses. Pick one before Biddeford burns it for heat.",
        "Biddeford's mill spins for one. Ask who.",
        nullptr, nullptr},
    {"Old Orchard's the last beach that still matters. Who gets the boardwalk?",
        "Old Orchard is the last beach. Ask who gets the boardwalk.",
        nullptr, nullptr},
    {"Portland's got the count. Name a boss, or we stay a mess of towns.",
        "Portland counts. Three towns on one side make a union.",
        nullptr, nullptr},
};
inline constexpr Beat shipment[] = {
    {"York hasn't said a word. I'm not chasing a load for a town that won't pick a side.",
        "The Kittery yard is waiting on York.",
        nullptr, nullptr},
    {"A load never made this yard. Avery's got the torn ledger on the Portland docks.",
        "A load never reached Kittery. Ask Avery at the Portland docks.",
        nullptr, nullptr},
    {"Ice held the unloading. Ledger's trash. Take it back to Blair before I burn it.",
        "The ledger is torn. Take it back to Blair Clarke.",
        nullptr, nullptr},
    {"Ledger's readable. The load was stolen, not lost. Figures.",
        "Blair matched the shipment. The load was diverted.",
        nullptr,
        "I wrote down that someone stole it. That's the whole investigation."},
};
inline constexpr Beat harmony[] = {
    {"Wood's still sitting out there like it wants to die. Haul it in.",
        "Harmony farm. Haul the cordwood in for Justin.",
        nullptr,
        "You lost a fight with a woodpile. That's a new low."},
    {"Goose took off through the orchard. She hates me. Go get the bird.",
        "The goose ran past the orchard. Bring her back.",
        nullptr,
        "You lost a goose in an orchard. She's smarter than you."},
    {"Bike won't turn. Chain's frozen. I've kicked it. Your turn.",
        "The bike by the barn will not turn. Free the chain.",
        nullptr,
        "Still frozen. Kicking it didn't work for me either."},
    {"Cyndal's radio is dead. No tube, no warning. Just us and the dark.",
        "Cyndal's radio is dead. Find the tube.",
        nullptr,
        "Radio's still a brick. The tube didn't walk back by itself."},
    {"Raiders are coming. I stand with Harmony, cut a deal, or keep this farm the hell out of it.",
        "The chores are done. The raids are coming. Justin has not chosen.",
        nullptr, nullptr},
};

inline constexpr Chapter chapters[] = {
    {"delivery", "Overdue Delivery", 0, delivery, 2},
    {"coast", "Who Holds the State", 1, coast, 5},
    {"shipment", "Missing Shipment", 2, shipment, 4},
    {"harmony", "Harmony Farm", 3, harmony, 5},
};

inline const Chapter* chapter(const char* id)
{
    for (const auto& item : chapters) {
        if (std::strcmp(item.id, id) == 0) return &item;
    }
    return nullptr;
}
inline const Beat* beat(const char* id, int step)
{
    const Chapter* item = chapter(id);
    if (!item || step < 0 || step >= item->count) return nullptr;
    return &item->beats[step];
}
}
