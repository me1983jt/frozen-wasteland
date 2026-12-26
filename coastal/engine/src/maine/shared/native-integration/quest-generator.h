#pragma once
#include <algorithm>
#include <array>
#include <string_view>
#include <cstring>
namespace maine::quests {

// Twelve slot templates. Each has a line pattern and noun pools keyed by town type.
// Hand-written towns (York and the arc towns) override with real lines.
// Unknown-bucket towns generate from these pools until the player completes a slot,
// which writes that town's nouns back into the atlas (discovery flag).

enum class TownType { Mill, Fishing, Border, Farm, Resort, Paper, Lime, Sardine, Ship, Wool, Unknown };

struct SlotTemplate {
    const char* id;
    const char* pattern; // %s = NPC name, %s = noun
    const char* skill;   // Repair, Outdoorsman, Speech, Barter, Sneak, Lockpick, Doctor
};

inline SlotTemplate slots[] = {
    {"fetch",    "The %s at %s needs parts before the cold sets in.", "Repair"},
    {"rumor",    "%s hasn't been seen since the %s went quiet.", "Speech"},
    {"dispute",  "%s and %s are at each other's throats over the %s.", "Barter"},
    {"night",    "A light's on in the %s after curfew. %s saw someone go in.", "Sneak"},
    {"weather",  "The %s is pinning everyone down. Help or hunker.", "Outdoorsman"},
    {"rival",    "A drifter named %s says they can do your %s job faster.", "Speech"},
    {"cache",    "A map in a bottle points under the %s. Dig before the ground locks.", "Outdoorsman"},
    {"debt",     "%s owes the %s a month of fees and is short.", "Barter"},
    {"supply",   "A crate washed up past the %s, stamped with a name nobody knows.", "Repair"},
    {"festival", "Midwinter at the %s. One wrong toast and it turns.", "Speech"},
    {"rescue",   "Someone's caught on the %s as the ice moves in. Timed run.", "Doctor"},
    {"message",  "A letter for %s that isn't from the coast authority.", "Speech"},
};

// Noun pools by town type. Fill per town in minor-quests.h.
struct NounPool {
    TownType type;
    const char* fetch_noun;
    const char* rumor_noun;
    const char* dispute_a;
    const char* dispute_b;
    const char* dispute_thing;
    const char* night_place;
    const char* night_witness;
    const char* weather_noun;
    const char* rival_job;
    const char* cache_place;
    const char* debt_creditor;
    const char* supply_place;
    const char* festival_place;
    const char* rescue_place;
    const char* message_recipient;
};

// Discovery flag: first completed slot in an unknown town writes nouns to atlas.
inline bool discovery_pending[64] = {};

inline const char* skill_for(const char* slot_id)
{
    for (const auto& s : slots) {
        if (std::strcmp(s.id, slot_id) == 0) return s.skill;
    }
    return "Speech";
}
}
