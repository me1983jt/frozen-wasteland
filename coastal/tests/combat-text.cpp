#include "maine/combat-text.h"

#include <array>
#include <cassert>
#include <cstring>

int main()
{
    using namespace fallout;
    using namespace fallout::maine;
    assert(std::strcmp(fallbackHitLocation(HIT_LOCATION_LEFT_ARM), "Left arm") == 0);
    assert(std::strcmp(fallbackHitLocation(-1), "Body") == 0);
    assert(fallbackCombatCondition(DAM_HIT) == nullptr);

    char text[120];
    formatFallbackCombatDamage(text, sizeof(text), "York %s", 7,
        DAM_KNOCKED_DOWN, HIT_LOCATION_TORSO, true);
    assert(std::strcmp(text, "York %s: critical hit, 7 damage to Torso. KNOCKED DOWN.") == 0);
    std::array<char, 12> clipped{};
    clipped.back() = 'X';
    formatFallbackCombatDamage(clipped.data(), clipped.size() - 1, "Long name",
        0, 0, HIT_LOCATION_UNCALLED, false);
    assert(clipped[10] == '\0' && clipped.back() == 'X');
}
