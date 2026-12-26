#include "trait.h"

#include <stdio.h>

#include "game.h"
#include "message.h"
#include "object.h"
#include "platform_compat.h"
#include "skill.h"
#include "stat.h"

namespace fallout {

// Provides metadata about traits.
typedef struct TraitDescription {
    // The name of trait.
    char* name;

    // The description of trait.
    //
    // The description is only used in character editor to inform player about
    // effects of this trait.
    char* description;

    // Identifier of art in [intrface.lst].
    int frmId;
} TraitDescription;

// 0x66BE38
static MessageList gTraitsMessageList;

// List of selected traits.
//
// 0x66BE40
static int gSelectedTraits[TRAITS_MAX_SELECTED_COUNT];

// 0x51DB84
static TraitDescription gTraitDescriptions[TRAIT_COUNT] = {
    { nullptr, nullptr, 55 },
    { nullptr, nullptr, 56 },
    { nullptr, nullptr, 57 },
    { nullptr, nullptr, 58 },
    { nullptr, nullptr, 59 },
    { nullptr, nullptr, 60 },
    { nullptr, nullptr, 61 },
    { nullptr, nullptr, 62 },
    { nullptr, nullptr, 63 },
    { nullptr, nullptr, 64 },
    { nullptr, nullptr, 65 },
    { nullptr, nullptr, 66 },
    { nullptr, nullptr, 67 },
    { nullptr, nullptr, 94 },
    { nullptr, nullptr, 69 },
    { nullptr, nullptr, 70 },
};

// 0x4B39F0
int traitsInit()
{
    if (!messageListInit(&gTraitsMessageList)) {
        return -1;
    }

    char path[COMPAT_MAX_PATH];
    snprintf(path, sizeof(path), "%s%s", asc_5186C8, "trait.msg");

    if (!messageListLoad(&gTraitsMessageList, path)) {
        return -1;
    }

    for (int trait = 0; trait < TRAIT_COUNT; trait++) {
        MessageListItem messageListItem;

        messageListItem.num = 100 + trait;
        if (messageListGetItem(&gTraitsMessageList, &messageListItem)) {
            gTraitDescriptions[trait].name = messageListItem.text;
        }

        messageListItem.num = 200 + trait;
        if (messageListGetItem(&gTraitsMessageList, &messageListItem)) {
            gTraitDescriptions[trait].description = messageListItem.text;
        }
    }

    static char nFast[] = "Runs hot";
    static char nBruiser[] = "Big swing";
    static char nSmall[] = "Small frame";
    static char nOne[] = "One hand";
    static char nFine[] = "Precision";
    static char nKami[] = "First in";
    static char nHeavy[] = "Heavy handed";
    static char nShot[] = "Fast shot";
    static char nMess[] = "Messy kills";
    static char nJinx[] = "Bad luck";
    static char nGood[] = "Good neighbor";
    static char nReliant[] = "Needs a dose";
    static char nResist[] = "Hard to dose";
    static char nCompany[] = "Easy company";
    static char nSkilled[] = "Skilled";
    static char nGifted[] = "Gifted";
    static char dFast[] = "You mend faster, and doses hit you harder.";
    static char dBruiser[] = "You hit harder in close and act a little slower.";
    static char dSmall[] = "You carry less and are harder to knock down.";
    static char dOne[] = "One-handed weapons suit you. Two-handed weapons do not.";
    static char dFine[] = "You hit more often and do a little less damage.";
    static char dKami[] = "You act first and get hit more.";
    static char dHeavy[] = "Your blows are heavier and less careful.";
    static char dShot[] = "You shoot faster and cannot take careful aim.";
    static char dMess[] = "Kills are loud and ugly.";
    static char dJinx[] = "Luck fails around you, and around everyone nearby.";
    static char dGood[] = "You talk and treat wounds better, and fight worse.";
    static char dReliant[] = "Doses work better on you, and you want them more.";
    static char dResist[] = "Doses do less, and you shake them off faster.";
    static char dCompany[] = "People warm up to you faster.";
    static char dSkilled[] = "You learn skills faster and gain levels slower.";
    static char dGifted[] = "You are sharper all around and learn skills slower.";
    gTraitDescriptions[TRAIT_FAST_METABOLISM].name = nFast;
    gTraitDescriptions[TRAIT_BRUISER].name = nBruiser;
    gTraitDescriptions[TRAIT_SMALL_FRAME].name = nSmall;
    gTraitDescriptions[TRAIT_ONE_HANDER].name = nOne;
    gTraitDescriptions[TRAIT_FINESSE].name = nFine;
    gTraitDescriptions[TRAIT_KAMIKAZE].name = nKami;
    gTraitDescriptions[TRAIT_HEAVY_HANDED].name = nHeavy;
    gTraitDescriptions[TRAIT_FAST_SHOT].name = nShot;
    gTraitDescriptions[TRAIT_BLOODY_MESS].name = nMess;
    gTraitDescriptions[TRAIT_JINXED].name = nJinx;
    gTraitDescriptions[TRAIT_GOOD_NATURED].name = nGood;
    gTraitDescriptions[TRAIT_CHEM_RELIANT].name = nReliant;
    gTraitDescriptions[TRAIT_CHEM_RESISTANT].name = nResist;
    gTraitDescriptions[TRAIT_SEX_APPEAL].name = nCompany;
    gTraitDescriptions[TRAIT_SKILLED].name = nSkilled;
    gTraitDescriptions[TRAIT_GIFTED].name = nGifted;
    gTraitDescriptions[TRAIT_FAST_METABOLISM].description = dFast;
    gTraitDescriptions[TRAIT_BRUISER].description = dBruiser;
    gTraitDescriptions[TRAIT_SMALL_FRAME].description = dSmall;
    gTraitDescriptions[TRAIT_ONE_HANDER].description = dOne;
    gTraitDescriptions[TRAIT_FINESSE].description = dFine;
    gTraitDescriptions[TRAIT_KAMIKAZE].description = dKami;
    gTraitDescriptions[TRAIT_HEAVY_HANDED].description = dHeavy;
    gTraitDescriptions[TRAIT_FAST_SHOT].description = dShot;
    gTraitDescriptions[TRAIT_BLOODY_MESS].description = dMess;
    gTraitDescriptions[TRAIT_JINXED].description = dJinx;
    gTraitDescriptions[TRAIT_GOOD_NATURED].description = dGood;
    gTraitDescriptions[TRAIT_CHEM_RELIANT].description = dReliant;
    gTraitDescriptions[TRAIT_CHEM_RESISTANT].description = dResist;
    gTraitDescriptions[TRAIT_SEX_APPEAL].description = dCompany;
    gTraitDescriptions[TRAIT_SKILLED].description = dSkilled;
    gTraitDescriptions[TRAIT_GIFTED].description = dGifted;

    // NOTE: Uninline.
    traitsReset();

    messageListRepositorySetStandardMessageList(STANDARD_MESSAGE_LIST_TRAIT, &gTraitsMessageList);

    return true;
}

// 0x4B3ADC
void traitsReset()
{
    for (int index = 0; index < TRAITS_MAX_SELECTED_COUNT; index++) {
        gSelectedTraits[index] = -1;
    }
}

// 0x4B3AF8
void traitsExit()
{
    messageListRepositorySetStandardMessageList(STANDARD_MESSAGE_LIST_TRAIT, nullptr);
    messageListFree(&gTraitsMessageList);
}

// Loads trait system state from save game.
//
// 0x4B3B08
int traitsLoad(File* stream)
{
    return fileReadInt32List(stream, gSelectedTraits, TRAITS_MAX_SELECTED_COUNT);
}

// Saves trait system state to save game.
//
// 0x4B3B28
int traitsSave(File* stream)
{
    return fileWriteInt32List(stream, gSelectedTraits, TRAITS_MAX_SELECTED_COUNT);
}

// Sets selected traits.
//
// 0x4B3B48
void traitsSetSelected(int trait1, int trait2)
{
    gSelectedTraits[0] = trait1;
    gSelectedTraits[1] = trait2;
}

// Returns selected traits.
//
// 0x4B3B54
void traitsGetSelected(int* trait1, int* trait2)
{
    *trait1 = gSelectedTraits[0];
    *trait2 = gSelectedTraits[1];
}

// Returns a name of the specified trait, or `NULL` if the specified trait is
// out of range.
//
// 0x4B3B68
char* traitGetName(int trait)
{
    if (trait < 0 || trait >= TRAIT_COUNT) {
        return nullptr;
    }
    switch (trait) {
    case TRAIT_BLOODY_MESS: {
        static char name[] = "Brutal";
        return name;
    }
    case TRAIT_JINXED: {
        static char name[] = "Crossed";
        return name;
    }
    case TRAIT_GOOD_NATURED: {
        static char name[] = "Neighborly";
        return name;
    }
    case TRAIT_CHEM_RELIANT: {
        static char name[] = "Hard user";
        return name;
    }
    case TRAIT_CHEM_RESISTANT: {
        static char name[] = "Steady";
        return name;
    }
    case TRAIT_SEX_APPEAL: {
        static char name[] = "Easy company";
        return name;
    }
    default:
        return gTraitDescriptions[trait].name;
    }
}

// Returns a description of the specified trait, or `NULL` if the specified
// trait is out of range.
//
// 0x4B3B88
char* traitGetDescription(int trait)
{
    return trait >= 0 && trait < TRAIT_COUNT ? gTraitDescriptions[trait].description : nullptr;
}

// Return an art ID of the specified trait, or `0` if the specified trait is
// out of range.
//
// 0x4B3BA8
int traitGetFrmId(int trait)
{
    return trait >= 0 && trait < TRAIT_COUNT ? gTraitDescriptions[trait].frmId : 0;
}

// Returns `true` if the specified trait is selected.
//
// 0x4B3BC8
bool traitIsSelected(int trait)
{
    return gSelectedTraits[0] == trait || gSelectedTraits[1] == trait;
}

// Returns stat modifier depending on selected traits.
//
// 0x4B3C7C
int traitGetStatModifier(int stat)
{
    int modifier = 0;

    switch (stat) {
    case STAT_STRENGTH:
        if (traitIsSelected(TRAIT_GIFTED)) {
            modifier += 1;
        }
        if (traitIsSelected(TRAIT_BRUISER)) {
            modifier += 2;
        }
        break;
    case STAT_PERCEPTION:
        if (traitIsSelected(TRAIT_GIFTED)) {
            modifier += 1;
        }
        break;
    case STAT_ENDURANCE:
        if (traitIsSelected(TRAIT_GIFTED)) {
            modifier += 1;
        }
        break;
    case STAT_CHARISMA:
        if (traitIsSelected(TRAIT_GIFTED)) {
            modifier += 1;
        }
        break;
    case STAT_INTELLIGENCE:
        if (traitIsSelected(TRAIT_GIFTED)) {
            modifier += 1;
        }
        break;
    case STAT_AGILITY:
        if (traitIsSelected(TRAIT_GIFTED)) {
            modifier += 1;
        }
        if (traitIsSelected(TRAIT_SMALL_FRAME)) {
            modifier += 1;
        }
        break;
    case STAT_LUCK:
        if (traitIsSelected(TRAIT_GIFTED)) {
            modifier += 1;
        }
        break;
    case STAT_MAXIMUM_ACTION_POINTS:
        if (traitIsSelected(TRAIT_BRUISER)) {
            modifier -= 2;
        }
        break;
    case STAT_ARMOR_CLASS:
        if (traitIsSelected(TRAIT_KAMIKAZE)) {
            modifier -= critterGetBaseStat(gDude, STAT_ARMOR_CLASS);
        }
        break;
    case STAT_MELEE_DAMAGE:
        if (traitIsSelected(TRAIT_HEAVY_HANDED)) {
            modifier += 4;
        }
        break;
    case STAT_CARRY_WEIGHT:
        if (traitIsSelected(TRAIT_SMALL_FRAME)) {
            modifier -= 10 * critterGetBaseStat(gDude, STAT_STRENGTH);
        }
        break;
    case STAT_SEQUENCE:
        if (traitIsSelected(TRAIT_KAMIKAZE)) {
            modifier += 5;
        }
        break;
    case STAT_HEALING_RATE:
        if (traitIsSelected(TRAIT_FAST_METABOLISM)) {
            modifier += 2;
        }
        break;
    case STAT_CRITICAL_CHANCE:
        if (traitIsSelected(TRAIT_FINESSE)) {
            modifier += 10;
        }
        break;
    case STAT_BETTER_CRITICALS:
        if (traitIsSelected(TRAIT_HEAVY_HANDED)) {
            modifier -= 30;
        }
        break;
    case STAT_RADIATION_RESISTANCE:
        if (traitIsSelected(TRAIT_FAST_METABOLISM)) {
            modifier -= critterGetBaseStat(gDude, STAT_RADIATION_RESISTANCE);
        }
        break;
    case STAT_POISON_RESISTANCE:
        if (traitIsSelected(TRAIT_FAST_METABOLISM)) {
            modifier -= critterGetBaseStat(gDude, STAT_POISON_RESISTANCE);
        }
        break;
    }

    return modifier;
}

// Returns skill modifier depending on selected traits.
//
// 0x4B40FC
int traitGetSkillModifier(int skill)
{
    int modifier = 0;

    if (traitIsSelected(TRAIT_GIFTED)) {
        modifier -= 10;
    }

    if (traitIsSelected(TRAIT_GOOD_NATURED)) {
        switch (skill) {
        case SKILL_SMALL_GUNS:
        case SKILL_BIG_GUNS:
        case SKILL_ENERGY_WEAPONS:
        case SKILL_UNARMED:
        case SKILL_MELEE_WEAPONS:
        case SKILL_THROWING:
            modifier -= 10;
            break;
        case SKILL_FIRST_AID:
        case SKILL_DOCTOR:
        case SKILL_SPEECH:
        case SKILL_BARTER:
            modifier += 15;
            break;
        }
    }

    return modifier;
}

} // namespace fallout
