#pragma once

#include <cstdio>

#include "combat_defs.h"
#include "obj_types.h"

namespace fallout::maine {

inline const char* fallbackHitLocation(int location)
{
    constexpr const char* names[]{
        "Head", "Left arm", "Right arm", "Torso", "Right leg", "Left leg", "Eyes", "Lower body", "Body",
    };
    static_assert(sizeof(names) / sizeof(names[0]) == HIT_LOCATION_COUNT);
    return location >= 0 && location < HIT_LOCATION_COUNT ? names[location] : "Body";
}

inline const char* fallbackCombatCondition(int flags)
{
    if (flags & DAM_DEAD) return "KILLED";
    if (flags & DAM_KNOCKED_OUT) return "UNCONSCIOUS";
    if (flags & DAM_KNOCKED_DOWN) return "KNOCKED DOWN";
    if (flags & DAM_ON_FIRE) return "BURNING";
    if (flags & DAM_BLIND) return "BLINDED";
    if (flags & DAM_CRIP_ARM_ANY) return "ARM INJURY";
    if (flags & DAM_CRIP_LEG_ANY) return "LEG INJURY";
    return nullptr;
}

inline void formatFallbackCombatDamage(char* text, std::size_t size,
    const char* name, int damage, int flags, int location, bool critical)
{
    const char* condition = fallbackCombatCondition(flags);
    const char* locationLabel = fallbackHitLocation(location);
    const char* event = critical ? "critical hit" : "hit";
    if (condition) {
        std::snprintf(text, size, "%s: %s, %d damage to %s. %s.",
            name, event, damage, locationLabel, condition);
    } else {
        std::snprintf(text, size, "%s: %s, %d damage to %s.",
            name, event, damage, locationLabel);
    }
}

} // namespace fallout::maine
