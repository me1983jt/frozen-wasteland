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
    {"The cart is late, and the ice has the road. Find Quinn at the York exit before this town picks a side.",
        "The cart is late. Quinn Ames is at the York road exit.",
        "Jordan has the crate. The shop in York Village is open.",
        "The crate is still out by the broken cart."},
    {"Axle snapped on the ice. The load is sitting in the ditch.",
        "Bring a dry crate from the broken cart back to Jordan.",
        "The crate is dry. Jordan will send another cart.",
        "That crate is no good. Look again."},
};
inline constexpr Beat coast[] = {
    {"York keeps the boats. Who holds the harbors when the ice comes in?",
        "York is first. Ask who keeps the harbors.",
        nullptr, nullptr},
    {"Wells and Ogunquit share one beach road. Who gets to call it theirs?",
        "Wells and Ogunquit are next. Ask who holds the beach road.",
        nullptr, nullptr},
    {"The Biddeford mill will not turn for two bosses. Who does it turn for?",
        "Biddeford's mill spins for one. Ask who.",
        nullptr, nullptr},
    {"Old Orchard is the last beach before the city. Who gets the boardwalk?",
        "Old Orchard is the last beach. Ask who gets the boardwalk.",
        nullptr, nullptr},
    {"Portland has the count. Who holds the state, or do we stay split?",
        "Portland counts. Three towns on one side make a union.",
        nullptr, nullptr},
};
inline constexpr Beat shipment[] = {
    {"York has not spoken. This yard will not chase a load until it does.",
        "The Kittery yard is waiting on York.",
        nullptr, nullptr},
    {"A load never reached this yard. Avery Frost has the ledger on the Portland docks.",
        "A load never reached Kittery. Ask Avery at the Portland docks.",
        nullptr, nullptr},
    {"The ice held the unloading. The ledger is torn. Take it back to Blair.",
        "The ledger is torn. Take it back to Blair Clarke.",
        nullptr, nullptr},
    {"I can match the tally now. That load was diverted.",
        "Blair matched the shipment. The load was diverted.",
        nullptr,
        "Blair logged the diversion. Someone else will match the tally."},
};
inline constexpr Beat harmony[] = {
    {"That wood is still in the weather. Haul it in before the snow takes it.",
        "Harmony farm. Haul the cordwood in for Justin.",
        nullptr,
        "The pile is iced down. You did not move it."},
    {"The goose ran past the orchard. She will not come when I call.",
        "The goose ran past the orchard. Bring her back.",
        nullptr,
        "You lost the tracks in the orchard."},
    {"The bike by the barn will not turn. The chain is frozen solid.",
        "The bike by the barn will not turn. Free the chain.",
        nullptr,
        "The chain is still frozen. The bike will not turn."},
    {"Cyndal's radio is dead. The tube is gone, and the road is quiet.",
        "Cyndal's radio is dead. Find the tube.",
        nullptr,
        "The radio stays dead. The tube is still missing."},
    {"Raids are coming up the farm road. I can stand with Harmony, deal, or keep this farm out of it.",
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
