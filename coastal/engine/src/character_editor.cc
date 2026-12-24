#include "maine/ui-messages.h"
#include "character_editor.h"

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "art.h"
#include "color.h"
#include "combat.h"
#include "critter.h"
#include "cycle.h"
#include "db.h"
#include "dbox.h"
#include "debug.h"
#include "delay.h"
#include "draw.h"
#include "game.h"
#include "game_mouse.h"
#include "game_sound.h"
#include "geometry.h"
#include "graph_lib.h"
#include "input.h"
#include "interface.h"
#include "item.h"
#include "kb.h"
#include "map.h"
#include "maine/material-ui.h"
#include "maine/menu-button.h"
#include "memory.h"
#include "message.h"
#include "mouse.h"
#include "object.h"
#include "palette.h"
#include "perk.h"
#include "platform_compat.h"
#include "proto.h"
#include "scripts.h"
#include "sfall_config.h"
#include "skill.h"
#include "stat.h"
#include "svga.h"
#include "text_font.h"
#include "trait.h"
#include "window_manager.h"
#include "word_wrap.h"
#include "worldmap.h"

namespace fallout {

#define RENDER_ALL_STATS 7

#define EDITOR_WINDOW_WIDTH 640
#define EDITOR_WINDOW_HEIGHT 480

#define NAME_BUTTON_X 9
#define NAME_BUTTON_Y 0

#define TAG_SKILLS_BUTTON_X 347
#define TAG_SKILLS_BUTTON_Y 26
#define TAG_SKILLS_BUTTON_CODE 536

#define NAME_BTN_CODE 517
#define AGE_BTN_CODE 519
#define SEX_BTN_CODE 520

#define OPTIONAL_TRAITS_LEFT_BTN_X 23
#define OPTIONAL_TRAITS_RIGHT_BTN_X 298
#define OPTIONAL_TRAITS_BTN_Y 352

#define OPTIONAL_TRAITS_BTN_CODE 555

#define OPTIONAL_TRAITS_BTN_SPACE 2

#define SPECIAL_STATS_BTN_X 149

#define PERK_WINDOW_WIDTH 573
#define PERK_WINDOW_HEIGHT 230

#define PERK_WINDOW_LIST_X 45
#define PERK_WINDOW_LIST_Y 43
#define PERK_WINDOW_LIST_WIDTH 192
#define PERK_WINDOW_LIST_HEIGHT 129

#define ANIMATE 0x01
#define RED_NUMBERS 0x02
#define BIG_NUM_WIDTH 14
#define BIG_NUM_HEIGHT 24
#define BIG_NUM_ANIMATION_DELAY 123

// TODO: Should be MAX(PERK_COUNT, TRAIT_COUNT).
#define DIALOG_PICKER_NUM_OPTIONS PERK_COUNT
#define TOWN_REPUTATION_COUNT 19
#define ADDICTION_REPUTATION_COUNT 8

typedef enum EditorFolder {
    EDITOR_FOLDER_PERKS,
    EDITOR_FOLDER_KARMA,
    EDITOR_FOLDER_KILLS,
} EditorFolder;

enum {
    EDITOR_DERIVED_STAT_ARMOR_CLASS,
    EDITOR_DERIVED_STAT_ACTION_POINTS,
    EDITOR_DERIVED_STAT_CARRY_WEIGHT,
    EDITOR_DERIVED_STAT_MELEE_DAMAGE,
    EDITOR_DERIVED_STAT_DAMAGE_RESISTANCE,
    EDITOR_DERIVED_STAT_POISON_RESISTANCE,
    EDITOR_DERIVED_STAT_RADIATION_RESISTANCE,
    EDITOR_DERIVED_STAT_SEQUENCE,
    EDITOR_DERIVED_STAT_HEALING_RATE,
    EDITOR_DERIVED_STAT_CRITICAL_CHANCE,
    EDITOR_DERIVED_STAT_COUNT,
};

enum {
    EDITOR_FIRST_PRIMARY_STAT,
    EDITOR_HIT_POINTS = 43,
    EDITOR_POISONED,
    EDITOR_RADIATED,
    EDITOR_EYE_DAMAGE,
    EDITOR_CRIPPLED_RIGHT_ARM,
    EDITOR_CRIPPLED_LEFT_ARM,
    EDITOR_CRIPPLED_RIGHT_LEG,
    EDITOR_CRIPPLED_LEFT_LEG,
    EDITOR_FIRST_DERIVED_STAT,
    EDITOR_FIRST_SKILL = EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_COUNT,
    EDITOR_TAG_SKILL = EDITOR_FIRST_SKILL + SKILL_COUNT,
    EDITOR_SKILLS,
    EDITOR_OPTIONAL_TRAITS,
    EDITOR_FIRST_TRAIT,
    EDITOR_BUTTONS_COUNT = EDITOR_FIRST_TRAIT + TRAIT_COUNT,
};

enum {
    EDITOR_GRAPHIC_BIG_NUMBERS,
    EDITOR_GRAPHIC_AGE_MASK,
    EDITOR_GRAPHIC_AGE_OFF,
    EDITOR_GRAPHIC_DOWN_ARROW_OFF,
    EDITOR_GRAPHIC_DOWN_ARROW_ON,
    EDITOR_GRAPHIC_NAME_MASK,
    EDITOR_GRAPHIC_NAME_ON,
    EDITOR_GRAPHIC_NAME_OFF,
    EDITOR_GRAPHIC_FOLDER_MASK, // mask for all three folders
    EDITOR_GRAPHIC_SEX_MASK,
    EDITOR_GRAPHIC_SEX_OFF,
    EDITOR_GRAPHIC_SEX_ON,
    EDITOR_GRAPHIC_SLIDER, // image containing small plus/minus buttons appeared near selected skill
    EDITOR_GRAPHIC_SLIDER_MINUS_OFF,
    EDITOR_GRAPHIC_SLIDER_MINUS_ON,
    EDITOR_GRAPHIC_SLIDER_PLUS_OFF,
    EDITOR_GRAPHIC_SLIDER_PLUS_ON,
    EDITOR_GRAPHIC_SLIDER_TRANS_MINUS_OFF,
    EDITOR_GRAPHIC_SLIDER_TRANS_MINUS_ON,
    EDITOR_GRAPHIC_SLIDER_TRANS_PLUS_OFF,
    EDITOR_GRAPHIC_SLIDER_TRANS_PLUS_ON,
    EDITOR_GRAPHIC_UP_ARROW_OFF,
    EDITOR_GRAPHIC_UP_ARROW_ON,
    EDITOR_GRAPHIC_LITTLE_RED_BUTTON_UP,
    EDITOR_GRAPHIC_LILTTLE_RED_BUTTON_DOWN,
    EDITOR_GRAPHIC_AGE_ON,
    EDITOR_GRAPHIC_AGE_BOX, // image containing right and left buttons with age stepper in the middle
    EDITOR_GRAPHIC_ATTRIBOX, // ??? black image with two little arrows (up and down) in the right-top corner
    EDITOR_GRAPHIC_ATTRIBWN, // ??? not sure where and when it's used
    EDITOR_GRAPHIC_CHARWIN, // ??? looks like metal plate
    EDITOR_GRAPHIC_DONE_BOX, // metal plate holding DONE button
    EDITOR_GRAPHIC_FEMALE_OFF,
    EDITOR_GRAPHIC_FEMALE_ON,
    EDITOR_GRAPHIC_MALE_OFF,
    EDITOR_GRAPHIC_MALE_ON,
    EDITOR_GRAPHIC_NAME_BOX, // placeholder for name
    EDITOR_GRAPHIC_LEFT_ARROW_UP,
    EDITOR_GRAPHIC_LEFT_ARROW_DOWN,
    EDITOR_GRAPHIC_RIGHT_ARROW_UP,
    EDITOR_GRAPHIC_RIGHT_ARROW_DOWN,
    EDITOR_GRAPHIC_BARARRWS, // ??? two arrows up/down with some strange knob at the top, probably for scrollbar
    EDITOR_GRAPHIC_OPTIONS_BASE, // options metal plate
    EDITOR_GRAPHIC_OPTIONS_BUTTON_OFF,
    EDITOR_GRAPHIC_OPTIONS_BUTTON_ON,
    EDITOR_GRAPHIC_KARMA_FOLDER_SELECTED, // all three folders with middle folder selected (karma)
    EDITOR_GRAPHIC_KILLS_FOLDER_SELECTED, // all theee folders with right folder selected (kills)
    EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED, // all three folders with left folder selected (perks)
    EDITOR_GRAPHIC_KARMAFDR_PLACEOLDER, // ??? placeholder for traits folder image <- this is comment from intrface.lst
    EDITOR_GRAPHIC_TAG_SKILL_BUTTON_OFF,
    EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON,
    EDITOR_GRAPHIC_COUNT,
};

typedef struct KarmaEntry {
    int gvar;
    int art_num;
    int name;
    int description;
} KarmaEntry;

typedef struct GenericReputationEntry {
    int threshold;
    int name;
} GenericReputationEntry;

typedef struct TownReputationEntry {
    int gvar;
    int city;
} TownReputationEntry;

typedef struct PerkDialogOption {
    // Depending on the current mode this value is the id of either
    // perk, trait (handling Mutate perk), or skill (handling Tag perk).
    int value;
    char* name;
} PerkDialogOption;

// TODO: Field order is probably wrong.
typedef struct KillInfo {
    const char* name;
    int killTypeId;
    int kills;
} KillInfo;

static int characterEditorWindowInit();
static void characterEditorWindowFree();
static int _get_input_str(int win, int cancelKeyCode, char* text, int maxLength, int x, int y, int textColor, int backgroundColor, int flags);
static void characterEditorDrawFolders();
static void characterEditorDrawPerksFolder();
static int characterEditorKillsCompare(const void* a1, const void* a2);
static int characterEditorDrawKillsFolder();
static void characterEditorDrawBigNumber(int x, int y, int flags, int value, int previousValue, int windowHandle);
static void characterEditorDrawPcStats();
static void characterEditorDrawPrimaryStat(int stat, bool animate, int previousValue);
static void characterEditorDrawGender();
static void characterEditorDrawAge();
static void characterEditorDrawName();
static void characterEditorDrawDerivedStats();
static void characterEditorDrawSkills(int a1);
static void characterEditorDrawCard();
static int characterEditorEditName();
static int characterEditorEditAge();
static void characterEditorEditGender();
static void characterEditorAdjustPrimaryStat(int eventCode);
static int characterEditorShowOptions();
static bool characterFileExists(const char* fname);
static int characterPrintToFile(const char* fileName);
static char* _AddSpaces(char* string, int length);
static char* _AddDots(char* string, int length);
static void characterEditorResetScreen();
static void characterEditorRegisterInfoAreas();
static void characterEditorSavePlayer();
static void characterEditorRestorePlayer();
static char* _itostndn(int value, char* dest);
static int characterEditorDrawCardWithOptions(int graphicId, const char* name, const char* attributes, char* description);
static void characterEditorHandleFolderButtonPressed();
static void characterEditorHandleInfoButtonPressed(int eventCode);
static void characterEditorHandleAdjustSkillButtonPressed(int a1);
static void characterEditorToggleTaggedSkill(int skill);
static void characterEditorDrawOptionalTraits();
static void characterEditorToggleOptionalTrait(int trait);
static void characterEditorDrawKarmaFolder();
static int characterEditorUpdateLevel();
static void perkDialogRefreshPerks();
static int perkDialogShow();
static int perkDialogHandleInput(int count, void (*refreshProc)());
static int perkDialogDrawPerks();
static void perkDialogRefreshTraits();
static bool perkDialogHandleMutatePerk();
static void perkDialogRefreshSkills();
static bool perkDialogHandleTagPerk();
static void perkDialogDrawSkills();
static int perkDialogDrawTraits(int a1);
static int perkDialogOptionCompare(const void* a1, const void* a2);
static int perkDialogDrawCard(int frmId, const char* name, const char* rank, char* description);
static void _pop_perks();
static int _is_supper_bonus();
static int characterEditorFolderViewInit();
static void characterEditorFolderViewScroll(int direction);
static void characterEditorFolderViewClear();
static int characterEditorFolderViewDrawHeading(const char* string);
static bool characterEditorFolderViewDrawString(const char* string);
static bool characterEditorFolderViewDrawKillsEntry(const char* name, int kills);
static int karmaInit();
static bool maineOldMark(int gvar);
static void karmaFree();
static int karmaEntryCompare(const void* a1, const void* a2);
static int genericReputationInit();
static void genericReputationFree();
static int genericReputationCompare(const void* a1, const void* a2);

static void customKarmaFolderInit();
static void customKarmaFolderFree();
static int customKarmaFolderGetFrmId();

static void customTownReputationInit();
static void customTownReputationFree();

static constexpr std::array<std::array<int, 2>, EDITOR_GRAPHIC_COUNT> kEditorGraphicSize{{
    {336, 24}, // big_numbers
    {81, 32}, // age_mask
    {81, 32}, // age_off
    {11, 14}, // down_arrow_off
    {11, 14}, // down_arrow_on
    {145, 35}, // name_mask
    {145, 35}, // name_on
    {145, 35}, // name_off
    {318, 33}, // folder_mask
    {80, 32}, // sex_mask
    {80, 32}, // sex_off
    {80, 32}, // sex_on
    {43, 29}, // slider
    {17, 12}, // slider_minus_off
    {17, 12}, // slider_minus_on
    {16, 12}, // slider_plus_off
    {16, 12}, // slider_plus_on
    {16, 12}, // slider_trans_minus_off
    {16, 12}, // slider_trans_minus_on
    {16, 12}, // slider_trans_plus_off
    {16, 12}, // slider_trans_plus_on
    {11, 14}, // up_arrow_off
    {11, 14}, // up_arrow_on
    {15, 16}, // little_red_button_up
    {15, 16}, // lilttle_red_button_down
    {81, 32}, // age_on
    {124, 29}, // age_box
    {308, 129}, // attribox
    {327, 480}, // attribwn
    {139, 72}, // charwin
    {108, 24}, // done_box
    {45, 42}, // female_off
    {45, 42}, // female_on
    {45, 43}, // male_off
    {45, 43}, // male_on
    {111, 20}, // name_box
    {20, 18}, // left_arrow_up
    {20, 18}, // left_arrow_down
    {20, 18}, // right_arrow_up
    {20, 18}, // right_arrow_down
    {15, 33}, // bararrws
    {164, 217}, // options_base
    {137, 34}, // options_button_off
    {137, 34}, // options_button_on
    {318, 33}, // karma_folder_selected
    {318, 33}, // kills_folder_selected
    {318, 33}, // perks_folder_selected
    {318, 33}, // karmafdr_placeolder
    {17, 11}, // tag_skill_button_off
    {17, 11}, // tag_skill_button_on
}};

// flags to preload fid
//
// 0x431D08
static const unsigned char gCharacterEditorFrmShouldCopy[EDITOR_GRAPHIC_COUNT] = {
    0,
    0,
    1,
    0,
    0,
    0,
    1,
    1,
    0,
    0,
    1,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    1,
    1,
    1,
    1,
    0,
    0,
};

// graphic ids for derived stats panel
// NOTE: the type originally short
//
// 0x431D3A
static const int gCharacterEditorDerivedStatFrmIds[EDITOR_DERIVED_STAT_COUNT] = {
    18,
    19,
    20,
    21,
    22,
    23,
    83,
    24,
    25,
    26,
};

// y offsets for stats +/- buttons
//
// 0x431D50
static const int gCharacterEditorPrimaryStatY[7] = {
    37,
    70,
    103,
    136,
    169,
    202,
    235,
};

// stat ids for derived stats panel
// NOTE: the type is originally short
//
// 0x431D6
static const int gCharacterEditorDerivedStatsMap[EDITOR_DERIVED_STAT_COUNT] = {
    STAT_ARMOR_CLASS,
    STAT_MAXIMUM_ACTION_POINTS,
    STAT_CARRY_WEIGHT,
    STAT_MELEE_DAMAGE,
    STAT_DAMAGE_RESISTANCE,
    STAT_POISON_RESISTANCE,
    STAT_RADIATION_RESISTANCE,
    STAT_SEQUENCE,
    STAT_HEALING_RATE,
    STAT_CRITICAL_CHANCE,
};

// 0x431D93
static char byte_431D93[64];

// 0x431DD4
static const int dword_431DD4[7] = {
    1000000,
    100000,
    10000,
    1000,
    100,
    10,
    1,
};

// 0x5016E4
static char byte_5016E4[] = "------";

// 0x50170B
static const double dbl_50170B = 14.4;

// 0x501713
static const double dbl_501713 = 19.2;

// 0x5018F0
static const double dbl_5018F0 = 19.2;

// 0x5019BE
static const double dbl_5019BE = 14.4;

// 0x518528
static bool gCharacterEditorIsoWasEnabled = false;

// 0x51852C
static int gCharacterEditorCurrentSkill = 0;

// 0x518534
static int gCharacterEditorSkillValueAdjustmentSliderY = 27;

// 0x518538
int gCharacterEditorRemainingCharacterPoints = 0;

// 0x51853C
static KarmaEntry* gKarmaEntries = nullptr;

// 0x518540
static int gKarmaEntriesLength = 0;

// 0x518544
static GenericReputationEntry* gGenericReputationEntries = nullptr;

// 0x518548
static int gGenericReputationEntriesLength = 0;

// 0x51854C
static const TownReputationEntry gTownReputationEntries[TOWN_REPUTATION_COUNT] = {
    { GVAR_TOWN_REP_ARROYO, CITY_ARROYO },
    { GVAR_TOWN_REP_KLAMATH, CITY_KLAMATH },
    { GVAR_TOWN_REP_THE_DEN, CITY_DEN },
    { GVAR_TOWN_REP_VAULT_CITY, CITY_VAULT_CITY },
    { GVAR_TOWN_REP_GECKO, CITY_GECKO },
    { GVAR_TOWN_REP_MODOC, CITY_MODOC },
    { GVAR_TOWN_REP_SIERRA_BASE, CITY_SIERRA_ARMY_BASE },
    { GVAR_TOWN_REP_BROKEN_HILLS, CITY_BROKEN_HILLS },
    { GVAR_TOWN_REP_NEW_RENO, CITY_NEW_RENO },
    { GVAR_TOWN_REP_REDDING, CITY_REDDING },
    { GVAR_TOWN_REP_NCR, CITY_NEW_CALIFORNIA_REPUBLIC },
    { GVAR_TOWN_REP_VAULT_13, CITY_VAULT_13 },
    { GVAR_TOWN_REP_SAN_FRANCISCO, CITY_SAN_FRANCISCO },
    { GVAR_TOWN_REP_ABBEY, CITY_ABBEY },
    { GVAR_TOWN_REP_EPA, CITY_ENV_PROTECTION_AGENCY },
    { GVAR_TOWN_REP_PRIMITIVE_TRIBE, CITY_PRIMITIVE_TRIBE },
    { GVAR_TOWN_REP_RAIDERS, CITY_RAIDERS },
    { GVAR_TOWN_REP_VAULT_15, CITY_VAULT_15 },
    { GVAR_TOWN_REP_GHOST_FARM, CITY_MODOC_GHOST_TOWN },
};

// 0x5185E4
static const int gAddictionReputationVars[ADDICTION_REPUTATION_COUNT] = {
    GVAR_NUKA_COLA_ADDICT,
    GVAR_BUFF_OUT_ADDICT,
    GVAR_MENTATS_ADDICT,
    GVAR_PSYCHO_ADDICT,
    GVAR_RADAWAY_ADDICT,
    GVAR_ALCOHOL_ADDICT,
    GVAR_ADDICT_JET,
    GVAR_ADDICT_TRAGIC,
};

// 0x518604
static const int gAddictionReputationFrmIds[ADDICTION_REPUTATION_COUNT] = {
    142,
    126,
    140,
    144,
    145,
    52,
    136,
    149,
};

// 0x518624
static int gCharacterEditorFolderViewScrollUpBtn = -1;

// 0x518628
static int gCharacterEditorFolderViewScrollDownBtn = -1;

// 0x56FB60
static char gCharacterEditorFolderCardString[256];

// 0x56FC60
static int gCharacterEditorSkillsBackup[SKILL_COUNT];

// 0x56FCA8
static MessageList gCharacterEditorMessageList;

// 0x56FCB0
static PerkDialogOption gPerkDialogOptionList[DIALOG_PICKER_NUM_OPTIONS];

// buttons for selecting traits
//
// 0x5700A8
static int gCharacterEditorOptionalTraitBtns[TRAIT_COUNT];

// 0x5700E8
static char* editorMessage(int id)
{
    MessageListItem item{};
    item.num = id;
    if (!messageListGetItem(&gCharacterEditorMessageList, &item)) {
        // Data-driven reputation definitions may supply IDs outside the built-in text.
        char label[48];
        snprintf(label, sizeof(label), "Reputation entry %d", id);
        if (!messageListAddText(&gCharacterEditorMessageList, id, label)
            || !messageListGetItem(&gCharacterEditorMessageList, &item)) {
            static char fallback[] = "Reputation";
            return fallback;
        }
    }
    return item.text;
}

// 0x5700F8
static char gCharacterEditorCardTitle[48];

// 0x570128
static char gPerkDialogCardTitle[48];

// buttons for tagging skills
//
// 0x570158
static int gCharacterEditorTagSkillBtns[SKILL_COUNT];

// pc name
//
// 0x5701A0
static char gCharacterEditorNameBackup[32];

// 0x570418
static unsigned char* gCharacterEditorFrmCopy[EDITOR_GRAPHIC_COUNT];

// 0x5705A8
static int gCharacterEditorFolderViewMaxLines;

// 0x5705AC
static int gCharacterEditorFolderViewCurrentLine;

// 0x5705B0
static int gCharacterEditorFolderCardFrmId;

// 0x5705B4
static int gCharacterEditorFolderViewTopLine;

// 0x5705B8
static char* gCharacterEditorFolderCardTitle;

// 0x5705BC
static char* gCharacterEditorFolderCardSubtitle;

// 0x5705C0
static int gCharacterEditorFolderViewOffsetY;

// 0x5705C4
static int gCharacterEditorKarmaFolderTopLine;

// 0x5705C8
static int gCharacterEditorFolderViewHighlightedLine;

// 0x5705CC
static char* gCharacterEditorFolderCardDescription;

// 0x5705D0
static int gCharacterEditorFolderViewNextY;

// 0x5705D4
static int gCharacterEditorKillsFolderTopLine;

// 0x5705D8
static int gCharacterEditorPerkFolderTopLine;

// 0x5705E0
static int gPerkDialogWindow;

// 0x5705E4
static int gCharacterEditorSliderPlusBtn;

// 0x5705E8
static int gCharacterEditorSliderMinusBtn;

// - stats buttons
//
// 0x5705EC
static int gCharacterEditorPrimaryStatMinusBtns[7];

// 0x570608
static unsigned char* gCharacterEditorWindowBuffer;

// 0x57060C
static int gCharacterEditorWindow;

// + stats buttons
//
// 0x570610
static int gCharacterEditorPrimaryStatPlusBtns[7];

// 0x57062C
static unsigned char* gPerkDialogWindowBuffer;

// 0x570630
static CritterProtoData gCharacterEditorDudeDataBackup;

// 0x5707A8
static int gPerkDialogCurrentLine;

// 0x5707AC

// unspent skill points
//
// 0x5707B0
static int gCharacterEditorUnspentSkillPointsBackup;

// 0x5707B4
static int gCharacterEditorLastLevel;

// 0x5707B8
static int gCharacterEditorOldFont;

// 0x5707BC
static int gCharacterEditorKillsCount;

// current hit points
//
// 0x5707C4
static int gCharacterEditorHitPointsBackup;

// 0x5707C8
static int gCharacterEditorMouseY; // mouse y

// 0x5707CC
static int gCharacterEditorMouseX; // mouse x

// 0x5707D0
static int characterEditorSelectedItem;

// 0x5707D4
static int characterEditorWindowSelectedFolder;

// 0x5707D8
static bool gCharacterEditorCardDrawn;

// 0x5707DC
static int gPerkDialogTopLine;

// 0x5707E0
static bool gPerkDialogCardDrawn;

// 0x5707E4
static int gCharacterEditorPerksBackup[PERK_COUNT];

// 0x5709C0
static unsigned int _repFtime;

// 0x5709C4
static unsigned int _frame_time;

// 0x5709C8
static int gCharacterEditorOldTaggedSkillCount;

// 0x5709CC
static int gCharacterEditorLastLevelBackup;

// 0x5709E8
static int gPerkDialogCardFrmId;

// 0x5709EC
static int gCharacterEditorCardFrmId;

// 0x5709D0
static bool gCharacterEditorIsCreationMode;

// 0x5709D4
static int gCharacterEditorTaggedSkillsBackup[NUM_TAGGED_SKILLS];

// 0x5709F0
static int gCharacterEditorOptionalTraitsBackup[3];

// current index for selecting new trait
//
// 0x5709FC
static int gCharacterEditorTempTraitCount;

// 0x570A00
static int gPerkDialogOptionCount;

// 0x570A04
static int gCharacterEditorTempTraits[3];

// 0x570A10
static int gCharacterEditorTaggedSkillCount;

// 0x570A14
static int gCharacterEditorTempTaggedSkills[NUM_TAGGED_SKILLS];

// 0x570A28
static char gCharacterEditorHasFreePerkBackup;

// 0x570A29
static unsigned char gCharacterEditorHasFreePerk;

// 0x570A2A
static unsigned char gCharacterEditorIsSkillsFirstDraw;

struct EditorArtwork {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;

    void allocate(int w, int h)
    {
        width = w;
        height = h;
        pixels.assign(static_cast<size_t>(w) * h, 0);
    }

    void unlock() { pixels.clear(); }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    unsigned char* getData() { return pixels.data(); }
};

static EditorArtwork _editorBackgroundFrmImage;
static EditorArtwork _editorFrmImages[EDITOR_GRAPHIC_COUNT];
static std::array<std::array<EditorArtwork, 2>, 3> gEditorFooterButtons;

static unsigned char editorColor(int r, int g, int b)
{
    return _colorTable[(r << 10) | (g << 5) | b];
}

static ::maine::material_ui::Colors editorColors()
{
    return {
        editorColor(3, 2, 2), editorColor(9, 7, 5), editorColor(14, 11, 7),
        editorColor(6, 5, 4), editorColor(13, 7, 4), editorColor(18, 12, 7),
        editorColor(9, 6, 4), editorColor(11, 7, 5), editorColor(6, 4, 3),
        editorColor(23, 17, 10),
    };
}

static void editorFace(EditorArtwork& art, ::maine::material_ui::Rect rect, bool pressed = false, bool selected = false)
{
    ::maine::material_ui::texture(art.getData(), art.width, art.width, art.height,
        rect, editorColors(), false, pressed, selected);
}

static void editorMark(EditorArtwork& art, int x, int y, int w, int h, unsigned char color)
{
    for (int row = std::max(0, y); row < std::min(y + h, art.height); ++row) {
        auto* start = art.getData() + row * art.width;
        std::fill(start + std::clamp(x, 0, art.width),
            start + std::clamp(x + w, 0, art.width), color);
    }
}

static void editorBuildGraphics()
{
    using ::maine::material_ui::Rect;
    const auto cream = editorColor(30, 26, 18);
    for (int id = 0; id < EDITOR_GRAPHIC_COUNT; ++id) {
        auto& art = _editorFrmImages[id];
        const auto [w, h] = kEditorGraphicSize[id];
        art.allocate(w, h);
        if (id == EDITOR_GRAPHIC_AGE_MASK || id == EDITOR_GRAPHIC_NAME_MASK
            || id == EDITOR_GRAPHIC_SEX_MASK || id == EDITOR_GRAPHIC_FOLDER_MASK) {
            std::fill(art.pixels.begin(), art.pixels.end(), 1);
            continue;
        }

        if (id == EDITOR_GRAPHIC_BIG_NUMBERS) {
            static constexpr unsigned digitSegments[]{0x3f, 0x06, 0x5b, 0x4f, 0x66,
                0x6d, 0x7d, 0x07, 0x7f, 0x6f, 0, 0x40};
            static constexpr Rect segments[]{
                {4, 3, 6, 2}, {10, 5, 2, 6}, {10, 13, 2, 6}, {4, 19, 6, 2},
                {2, 13, 2, 6}, {2, 5, 2, 6}, {4, 11, 6, 2},
            };
            std::fill(art.pixels.begin(), art.pixels.end(), editorColor(4, 4, 3));
            for (int bank = 0; bank < 2; ++bank) {
                const auto ink = bank == 0 ? cream : editorColor(31, 14, 8);
                for (int digit = 0; digit < 12; ++digit) {
                    for (unsigned bit = 0; bit < std::size(segments); ++bit) {
                        if (digitSegments[digit] & (1U << bit)) {
                            const auto& r = segments[bit];
                            editorMark(art, r.x + 14 * (bank * 12 + digit), r.y, r.w, r.h, ink);
                        }
                    }
                }
            }
            continue;
        }

        if (id >= EDITOR_GRAPHIC_KARMA_FOLDER_SELECTED && id <= EDITOR_GRAPHIC_KARMAFDR_PLACEOLDER) {
            std::fill(art.pixels.begin(), art.pixels.end(), editorColor(5, 4, 3));
            const int selected = id == EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED ? 0
                : id == EDITOR_GRAPHIC_KILLS_FOLDER_SELECTED ? 2 : 1;
            for (int tab = 0; tab < 3; ++tab) {
                editorFace(art, {12 + 98 * tab, 1, 98, h - 1}, false, tab == selected);
            }
            continue;
        }

        const bool pressed = id == EDITOR_GRAPHIC_NAME_ON || id == EDITOR_GRAPHIC_AGE_ON
            || id == EDITOR_GRAPHIC_SEX_ON || id == EDITOR_GRAPHIC_OPTIONS_BUTTON_ON
            || id == EDITOR_GRAPHIC_LILTTLE_RED_BUTTON_DOWN || id == EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON
            || id == EDITOR_GRAPHIC_FEMALE_ON || id == EDITOR_GRAPHIC_MALE_ON
            || id == EDITOR_GRAPHIC_DOWN_ARROW_ON || id == EDITOR_GRAPHIC_UP_ARROW_ON
            || id == EDITOR_GRAPHIC_LEFT_ARROW_DOWN || id == EDITOR_GRAPHIC_RIGHT_ARROW_DOWN
            || (id >= EDITOR_GRAPHIC_SLIDER_MINUS_ON && id <= EDITOR_GRAPHIC_SLIDER_TRANS_PLUS_ON
                && id % 2 == 0);
        editorFace(art, {0, 0, w, h}, pressed);
        if (id >= EDITOR_GRAPHIC_SLIDER_MINUS_OFF && id <= EDITOR_GRAPHIC_SLIDER_TRANS_PLUS_ON) {
            editorMark(art, w / 2 - 3, h / 2, 7, 1, cream);
            if (id == EDITOR_GRAPHIC_SLIDER_PLUS_OFF || id == EDITOR_GRAPHIC_SLIDER_PLUS_ON
                || id == EDITOR_GRAPHIC_SLIDER_TRANS_PLUS_OFF || id == EDITOR_GRAPHIC_SLIDER_TRANS_PLUS_ON) {
                editorMark(art, w / 2, h / 2 - 3, 1, 7, cream);
            }
        } else if (id == EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON || id == EDITOR_GRAPHIC_TAG_SKILL_BUTTON_OFF) {
            const auto mark = pressed ? cream : editorColor(16, 13, 8);
            editorMark(art, w / 2 - 2, h / 2 - 2, 5, 5, mark);
        } else if (id == EDITOR_GRAPHIC_DOWN_ARROW_OFF || id == EDITOR_GRAPHIC_DOWN_ARROW_ON
            || id == EDITOR_GRAPHIC_UP_ARROW_OFF || id == EDITOR_GRAPHIC_UP_ARROW_ON
            || (id >= EDITOR_GRAPHIC_LEFT_ARROW_UP && id <= EDITOR_GRAPHIC_RIGHT_ARROW_DOWN)) {
            for (int row = 0; row < 4; ++row) {
                const int spread = 2 * row + 1;
                if (id <= EDITOR_GRAPHIC_DOWN_ARROW_ON || id == EDITOR_GRAPHIC_UP_ARROW_OFF || id == EDITOR_GRAPHIC_UP_ARROW_ON) {
                    const int y = h / 2 + (id <= EDITOR_GRAPHIC_DOWN_ARROW_ON ? 1 - row : row - 2);
                    editorMark(art, w / 2 - row, y, spread, 1, cream);
                } else {
                    const int direction = id <= EDITOR_GRAPHIC_LEFT_ARROW_DOWN ? 1 : -1;
                    editorMark(art, w / 2 + direction * (row - 2), h / 2 - row, 1, spread, cream);
                }
            }
        }
    }
}

static void editorBuildBackground()
{
    auto& background = _editorBackgroundFrmImage;
    background.allocate(EDITOR_WINDOW_WIDTH, EDITOR_WINDOW_HEIGHT);
    ::maine::material_ui::texture(background.getData(), background.width, background.width, background.height,
        {0, 0, background.width, background.height}, editorColors(), true);
    editorFace(background, {7, 34, 167, 277});
    editorFace(background, {181, 34, 155, 277});
    editorFace(background, {343, 2, 289, 250});
    editorFace(background, {338, 260, 292, 183});
    editorFace(background, {10, 318, 323, 125});
    editorFace(background, {10, 446, 620, 30});

    static constexpr const char* labels[]{"STR", "PER", "END", "CHA", "INT", "AGI", "LCK"};
    const int oldFont = fontGetCurrent();
    fontSetCurrent(103);
    for (int i = 0; i < 7; ++i) {
        const int y = gCharacterEditorPrimaryStatY[i] + 8;
        fontDrawText(background.getData() + y * background.width + 17,
            labels[i], 38, background.width, editorColor(28, 23, 16));
    }
    fontSetCurrent(oldFont);
}

static void editorBuildFooterButton(int slot, int x, int eventCode, int labelId)
{
    constexpr int width = 92;
    constexpr int height = 24;
    auto* label = editorMessage(labelId);
    auto& art = gEditorFooterButtons[slot];
    for (int state = 0; state < 2; ++state) {
        auto& face = art[state];
        face.allocate(width, height);
        editorFace(face, {0, 0, width, height}, state != 0, eventCode == 500);
        if (label != nullptr) {
            const int textX = std::max(3, (width - fontGetStringWidth(label)) / 2);
            const int textY = std::max(0, (height - fontGetLineHeight()) / 2);
            fontDrawText(face.getData() + textY * width + textX, label,
                width - textX - 3, width, editorColor(30, 26, 18));
        }
    }
    const int button = buttonCreate(gCharacterEditorWindow, x, 449, width, height,
        -1, -1, -1, eventCode, art[0].getData(), art[1].getData(), nullptr, 0);
    if (button != -1) {
        buttonSetCallbacks(button, _gsound_red_butt_press, _gsound_red_butt_release);
    }
}
static std::array<unsigned char, PERK_WINDOW_WIDTH * PERK_WINDOW_HEIGHT> gPerkDialogBackdrop;

struct CustomKarmaFolderDescription {
    int frmId;
    int threshold;
};

static std::vector<CustomKarmaFolderDescription> gCustomKarmaFolderDescriptions;
static std::vector<TownReputationEntry> gCustomTownReputationEntries;

// Return -1 to open the detailed legacy sheet with the same edit session.
// Paint the derived combat and travel stats on their own record page.
static bool characterEditorShowDerivedRecord()
{
    constexpr int width = 584;
    constexpr int height = 364;
    constexpr int openLegacy = 18131;
    const int win = windowCreate((screenGetWidth() - width) / 2,
        (screenGetHeight() - height) / 2, width, height, _colorTable[0],
        WINDOW_MODAL | WINDOW_MOVE_ON_TOP);
    if (win == -1) return false;

    auto* pixels = windowGetBuffer(win);
    const int oldFont = fontGetCurrent();
    const auto rgb = [](int r, int g, int b) { return _colorTable[(r << 10) | (g << 5) | b]; };
    const ::maine::material_ui::Colors metal{
        rgb(4, 3, 2), rgb(9, 9, 6), rgb(14, 12, 8), rgb(6, 5, 3),
        rgb(13, 8, 4), rgb(17, 11, 6), 0, 0, 0, rgb(20, 15, 10)
    };
    ::maine::material_ui::texture(pixels, width, width, height,
        {0, 0, width, height}, metal, false);
    mainePaintWindow(pixels, width, height);
    maineWindowTrueColor(win, pixels, width, height);
    fontSetCurrent(103);
    windowDrawText(win, "Character Record", 440, 24, 20, rgb(30, 27, 21) | 0x2000000);

    fontSetCurrent(101);
    char header[112];
    snprintf(header, sizeof(header), "%s  |  Level %d  |  %d unspent skill points",
        critterGetName(gDude), pcGetStat(PC_STAT_LEVEL), pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS));
    windowDrawText(win, header, 528, 24, 46, rgb(28, 26, 20) | 0x2000000);
    for (int index = 0; index < EDITOR_DERIVED_STAT_COUNT; ++index) {
        const int x = 24 + (index / 5) * 274;
        const int y = 75 + (index % 5) * 42;
        const int stat = gCharacterEditorDerivedStatsMap[index];
        ::maine::material_ui::texture(pixels, width, width, height,
            {x, y, 260, 36}, metal, false);
        const bool percent = stat == STAT_DAMAGE_RESISTANCE || stat == STAT_POISON_RESISTANCE
            || stat == STAT_RADIATION_RESISTANCE || stat == STAT_CRITICAL_CHANCE;
        char value[24];
        snprintf(value, sizeof(value), percent ? "%d%%" : "%d", critterGetStat(gDude, stat));
        const int valueWidth = fontGetStringWidth(value);
        windowDrawText(win, statGetName(stat), 189, x + 10, y + 11, rgb(28, 26, 20) | 0x2000000);
        windowDrawText(win, value, valueWidth, x + 245 - valueWidth, y + 11, rgb(28, 28, 15) | 0x2000000);
    }

    MaineMenuButtonArt legacyArt;
    MaineMenuButtonArt backArt;
    const bool ready = maineMenuButton(win, {24, 309, 172, 38}, "Full record", openLegacy, legacyArt) != -1
        && maineMenuButton(win, {388, 309, 172, 38}, "Back", KEY_ESCAPE, backArt) != -1;
    int key = KEY_ESCAPE;
    if (ready) {
        windowRefresh(win);
        while (!_game_user_wants_to_quit) {
            sharedFpsLimiter.mark();
            key = inputGetInput();
            if (key == KEY_ESCAPE || key == KEY_RETURN || key == openLegacy) break;
            renderPresent();
            sharedFpsLimiter.throttle();
        }
    }
    windowDestroy(win);
    fontSetCurrent(oldFont);
    return key == openLegacy;
}

static int characterEditorShowFieldRecord(bool creation)
{
    constexpr int tabEvent = 18000;
    constexpr int rowEvent = 18010;
    constexpr int prevEvent = 18020;
    constexpr int nextEvent = 18021;
    constexpr int upgradeEvent = 18022;
    constexpr int exitEvent = 18023;
    constexpr int detailsEvent = 18024;
    constexpr int cancelEvent = 18025;
    constexpr int nameEvent = 18026;
    constexpr int addStatEvent = 18030;
    constexpr int subStatEvent = 18040;
    constexpr int rows = PRIMARY_STAT_COUNT;

    const int width = screenGetWidth();
    const int height = screenGetHeight();
    if (width < 640 || height < 480) {
        return -1;
    }
    const int win = windowCreate(0, 0, width, height, 0, WINDOW_MODAL | WINDOW_HIDDEN);
    if (win == -1) {
        return -1;
    }

    using ::maine::material_ui::Rect;
    const int margin = 12;
    const int gap = 6;
    const int bodyY = 108;
    const int footerY = height - 54;
    const int rowHeight = (footerY - bodyY - 42) / rows;
    const int leftWidth = (width - 2 * margin - gap) / 2;
    const int rightX = margin + leftWidth + gap;
    const int rightWidth = width - margin - rightX;
    const int tabCount = creation ? 3 : 4;
    const int tabWidth = (width - 2 * margin - (tabCount - 1) * gap) / tabCount;
    const int footerWidth = (width - 2 * margin - 2 * gap) / 3;

    const auto rgb = [](int r, int g, int b) { return _colorTable[(r << 10) | (g << 5) | b]; };
    const ::maine::material_ui::Colors gunmetal{
        rgb(4, 3, 2), rgb(8, 6, 4), rgb(12, 9, 6), rgb(5, 4, 3),
        rgb(12, 7, 4), rgb(17, 10, 5), 0, 0, 0, rgb(18, 15, 10)
    };
    auto olive = gunmetal;
    olive.olive = rgb(9, 10, 5);
    olive.oliveLight = rgb(12, 13, 8);
    auto* pixels = windowGetBuffer(win);

    const auto plate = [&](Rect box, bool selected = false, bool enabled = true) {
        ::maine::material_ui::texture(pixels, width, width, height, box,
            selected ? olive : gunmetal, false, false, selected, enabled);
    };
    auto recessed = gunmetal;
    recessed.olive = rgb(5, 4, 3);
    recessed.oliveDark = rgb(4, 3, 2);
    recessed.oliveLight = rgb(8, 6, 4);
    const auto well = [&](Rect box) {
        plate(box);
        ::maine::material_ui::texture(pixels, width, width, height,
            {box.x + 3, box.y + 3, box.w - 6, box.h - 6}, recessed, false);
    };
    const auto label = [&](Rect box, const char* value, bool centered = false, bool enabled = true) {
        if (value == nullptr || box.w <= 16 || box.h < fontGetLineHeight()) {
            return;
        }
        const int textWidth = fontGetStringWidth(value);
        const int x = box.x + (centered && textWidth < box.w - 16 ? (box.w - textWidth) / 2 : 8);
        const int y = box.y + (box.h - fontGetLineHeight()) / 2;
        fontDrawText(pixels + y * width + x, value, box.x + box.w - x - 8, width,
            enabled ? rgb(29, 27, 21) : rgb(17, 16, 14));
    };
    const auto tabBox = [&](int i) { return Rect{margin + i * (tabWidth + gap), 55, tabWidth, 45}; };
    const auto rowBox = [&](int i) { return Rect{margin, bodyY + i * rowHeight, leftWidth, rowHeight - 3}; };
    const auto statButton = [&](int i, bool add) {
        const Rect box = rowBox(i);
        return Rect{box.x + box.w - (add ? 51 : 139), box.y + 3, 42, box.h - 6};
    };
    const auto footerBox = [&](int i) { return Rect{margin + i * (footerWidth + gap), footerY, footerWidth, 42}; };
    const Rect previous{margin, footerY - 40, (leftWidth - gap) / 2, 34};
    const Rect next{previous.x + previous.w + gap, previous.y, previous.w, previous.h};
    const Rect upgrade{rightX + 8, footerY - 58, rightWidth - 16, 46};
    const auto hit = [&](Rect box, int code) {
        return buttonCreate(win, box.x, box.y, box.w, box.h, -1, -1, -1, code,
            nullptr, nullptr, nullptr, 0) != -1;
    };
    const Rect header{margin, 5, width - 2 * margin, 44};
    const Rect nameBox{width - margin - 150, 5, 150, 44};
    bool registered = hit(previous, prevEvent) && hit(next, nextEvent) && hit(upgrade, upgradeEvent)
        && hit(footerBox(0), cancelEvent) && hit(footerBox(1), detailsEvent) && hit(footerBox(2), exitEvent);
    for (int i = 0; i < tabCount && registered; ++i) {
        registered = hit(tabBox(i), tabEvent + i);
    }
    for (int i = 0; i < rows && registered; ++i) {
        registered = hit(rowBox(i), rowEvent + i);
    }
    if (creation && registered) {
        registered = hit(nameBox, nameEvent);
        for (int i = 0; i < rows && registered; ++i) {
            registered = hit(statButton(i, true), addStatEvent + i)
                && hit(statButton(i, false), subStatEvent + i);
        }
    }
    if (!registered) {
        windowDestroy(win);
        return -1;
    }

    int traits[2];
    traitsGetSelected(&traits[0], &traits[1]);
    int activeTraits[2];
    int traitCount = 0;
    for (const int trait : traits) {
        if (trait >= 0 && trait < TRAIT_COUNT) {
            activeTraits[traitCount++] = trait;
        }
    }

    int tab = 0;
    int first = 0;
    int selected = 0;
    int result = -1;
    const int oldFont = fontGetCurrent();
    std::vector<int> perks;
    const auto refreshPerks = [&] {
        perks.clear();
        if (!creation) {
            for (int perk = 0; perk < PERK_COUNT; ++perk) {
                if (perkGetRank(gDude, perk) > 0) perks.push_back(perk);
            }
        }
    };
    refreshPerks();
    const char* tabs[] = {"SPECIAL", "Skills", "Traits", "Perks"};

    bool redraw = true;
    bool panelRegistered = false;
    windowShow(win);
    while (true) {
        sharedFpsLimiter.mark();
        fontSetCurrent(103);
        const int total = tab == 0 ? PRIMARY_STAT_COUNT : tab == 1 ? skillShownCount() : tab == 3 ? static_cast<int>(perks.size()) : creation ? TRAIT_COUNT : traitCount;
        const int points = pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS);
        int eligiblePerks[PERK_COUNT];
        const int perkChoices = !creation && tab == 3 && gCharacterEditorHasFreePerk
            ? perkGetAvailablePerks(gDude, eligiblePerks) : 0;
        const int skillPick = tab == 1 ? skillShownAt(selected) : selected;
        const int skillValue = tab == 1 ? skillGetValue(gDude, skillPick) : 0;
        const int cost = tab == 1 ? skillsGetCost(skillValue) : 0;
        const bool canUpgrade = tab == 1 && skillValue < 300 && points >= cost;

        const auto tagged = [&](int n) {
            return std::find(gCharacterEditorTempTaggedSkills,
                gCharacterEditorTempTaggedSkills + NUM_TAGGED_SKILLS, n)
                != gCharacterEditorTempTaggedSkills + NUM_TAGGED_SKILLS;
        };
        const auto chosenTrait = [&](int n) {
            return n == gCharacterEditorTempTraits[0] || n == gCharacterEditorTempTraits[1];
        };
        const bool ready = creation && gCharacterEditorRemainingCharacterPoints == 0
            && gCharacterEditorTaggedSkillCount == 0 && !_is_supper_bonus();

        if (redraw) {
            plate({0, 0, width, height});
            mainePaintWindow(pixels, width, height);
            if (!panelRegistered) {
                panelRegistered = maineWindowTrueColor(win, pixels, width, height);
            }
            char text[128];
            snprintf(text, sizeof(text), "Field Record   |   Level %d", pcGetStat(PC_STAT_LEVEL));
            const Rect titleBand{header.x + header.w / 5, header.y,
                3 * header.w / 5, header.h};
            well(titleBand);
            label(titleBand, creation ? "Character Creation" : text, true);
            if (creation) {
                plate(nameBox);
                label(nameBox, "Edit name", true);
            }
            for (int i = 0; i < tabCount; ++i) {
                const Rect button = tabBox(i);
                plate(button, tab == i);
                mainePaintButton(pixels + button.y * width + button.x, button.w, button.h,
                    tab == i ? MaineButtonState::Selected : MaineButtonState::Normal, width);
                label(tabBox(i), tabs[i], true);
            }
            const int bodyHeight = footerY - bodyY + 5;
            well({margin - 5, bodyY - 5, leftWidth + 9, bodyHeight});
            well({rightX - 2, bodyY - 5, rightWidth + 7, bodyHeight});
            for (int i = 0; i < rows && first + i < total; ++i) {
                const int n = first + i;
                const Rect box = rowBox(i);
                plate(box, selected == n);
                const int rowId = tab == 1 ? skillShownAt(n) : n;
                const char* name = tab == 0 ? statGetName(n) : tab == 1 ? skillGetName(rowId) : tab == 3 ? perkGetName(perks[n]) : traitGetName(creation ? n : activeTraits[n]);
                const bool statControls = creation && tab == 0;
                const bool marked = creation && (tab == 1 ? tagged(rowId) : tab == 2 && chosenTrait(n));
                label({box.x, box.y, box.w - (statControls ? 138 : 68), box.h}, name);
                if (statControls) {
                    plate(statButton(i, false));
                    label(statButton(i, false), "-", true);
                    plate(statButton(i, true));
                    label(statButton(i, true), "+", true);
                }
                if (tab == 0 || tab == 1 || tab == 3) {
                    snprintf(text, sizeof(text), tab == 1 ? "%d%%" : "%d",
                        tab == 3 ? perkGetRank(gDude, perks[n]) : tab == 0 ? critterGetStat(gDude, n) : skillGetValue(gDude, rowId));
                    label({box.x + box.w - (statControls ? 88 : 68), box.y, statControls ? 44 : 68, box.h}, text, true);
                }
                if (marked) {
                    label({box.x + box.w - 135, box.y, 70, box.h}, tab == 1 ? "TAGGED" : "CHOSEN", true);
                }
            }
            if (total > rows) {
                plate(previous, false, first > 0);
                plate(next, false, first + rows < total);
                label(previous, "Previous", true, first > 0);
                label(next, "Next", true, first + rows < total);
            }
            const Rect pointsBox{rightX + 8, bodyY + 8, rightWidth - 16, 35};
            if (creation) {
                if (tab == 0) {
                    snprintf(text, sizeof(text), "%d SPECIAL points available", gCharacterEditorRemainingCharacterPoints);
                } else if (tab == 1) {
                    snprintf(text, sizeof(text), "%d skill tags available", gCharacterEditorTaggedSkillCount);
                } else {
                    snprintf(text, sizeof(text), "%s", "Choose up to two traits");
                }
                plate(pointsBox, true);
                label(pointsBox, text, true);
            } else {
                if (tab == 0) {
                    const int bonus = critterGetBonusStat(gDude, selected);
                    snprintf(text, sizeof(text), "Current %d  |  Bonus %+d", critterGetStat(gDude, selected), bonus);
                } else {
                    if (tab == 3 && gCharacterEditorHasFreePerk) {
                        snprintf(text, sizeof(text), "%d available perks  |  %d unspent skill points", perkChoices, points);
                    } else {
                        snprintf(text, sizeof(text), "%d unspent skill points", points);
                    }
                }
                plate(pointsBox, true);
                label(pointsBox, text, true);
            }
            const char* title = tab == 0 ? statGetName(selected)
                : tab == 1 ? skillGetName(skillPick)
                : tab == 3 ? (perks.empty() ? "No perks yet" : perkGetName(perks[selected]))
                : (creation || traitCount) ? traitGetName(creation ? selected : activeTraits[selected]) : "No traits selected";
            const char* description = tab == 0 ? statGetDescription(selected)
                : tab == 1 ? skillGetDescription(skillPick)
                : tab == 3 ? (perks.empty() ? nullptr : perkGetDescription(perks[selected]))
                : (creation || traitCount) ? traitGetDescription(creation ? selected : activeTraits[selected]) : nullptr;
            label({rightX + 8, bodyY + 52, rightWidth - 16, 32}, title);
            bufferFill(pixels + (bodyY + 84) * width + rightX + 16,
                rightWidth - 32, 1, width, rgb(13, 11, 6));
            short breaks[WORD_WRAP_MAX_COUNT];
            short count;
            if (description != nullptr && wordWrap(description, rightWidth - 32, breaks, &count) == 0) {
                const int lineHeight = fontGetLineHeight() + 4;
                int y = bodyY + 90;
                for (int i = 0; i + 1 < count && y + lineHeight <= upgrade.y; ++i, y += lineHeight) {
                    snprintf(text, sizeof(text), "%.*s", breaks[i + 1] - breaks[i], description + breaks[i]);
                    label({rightX + 8, y, rightWidth - 16, lineHeight}, text);
                }
            }
            if (creation && tab != 0) {
                const bool marked = tab == 1 ? tagged(skillPick) : chosenTrait(selected);
                plate(upgrade, true);
                label(upgrade, tab == 1 ? (marked ? "Remove skill tag" : "Tag skill")
                    : (marked ? "Remove trait" : "Choose trait"), true);
            } else if (!creation && tab == 1) {
                plate(upgrade, canUpgrade, canUpgrade);
                snprintf(text, sizeof(text), "Increase skill (%d pt)", cost);
                label(upgrade, text, true, canUpgrade);
            }
            if (!creation && tab == 3 && gCharacterEditorHasFreePerk) {
                plate(upgrade, perkChoices > 0, perkChoices > 0);
                label(upgrade, perkChoices > 0 ? "Compare and choose a perk" : "No eligible perks yet", true, perkChoices > 0);
            } else if (!creation && tab == 0) {
                auto* armor = critterGetArmor(gDude);
                if (armor != nullptr) {
                    snprintf(text, sizeof(text), "Armor contributes %+d AC", armorGetArmorClass(armor));
                } else {
                    snprintf(text, sizeof(text), "No armor equipped");
                }
                label(upgrade, text, true);
            }
            if (creation && !ready) {
                const char* hint = gCharacterEditorRemainingCharacterPoints != 0 ? "Spend all SPECIAL points"
                    : gCharacterEditorTaggedSkillCount != 0 ? "Choose all skill tags"
                    : "Adjust SPECIAL values to 10 or below";
                label(upgrade, tab == 0 ? hint : "", true);
            }
            const char* footerLabels[] = {creation ? "Back" : "Cancel changes",
                creation ? "More options" : "Derived stats", creation ? "Continue" : "Back to game"};
            for (int i = 0; i < 3; ++i) {
                const bool enabled = i != 2 || !creation || ready;
                plate(footerBox(i), i == 2, enabled);
                label(footerBox(i), footerLabels[i], true, enabled);
            }
            windowRefresh(win);
            redraw = false;
        }
        renderPresent();

        int key = inputGetInput();
        convertMouseWheelToArrowKey(&key);
        if ((key == exitEvent || key == KEY_RETURN) && (!creation || ready)) {
            if (creation && compat_stricmp(critterGetName(gDude), "None") == 0) {
                char warning[128];
                snprintf(warning, sizeof(warning), "%s",
                    editorMessage(160));
                const char* prompt[] = {
                    editorMessage(161)
                };
                soundPlayFile("iisxxxx1");
                if (showDialogBox(warning, prompt, 1, 192, 126, _colorTable[32328],
                        nullptr, _colorTable[32328], DIALOG_BOX_YES_NO) == 0) {
                    redraw = true;
                    sharedFpsLimiter.throttle();
                    continue;
                }
            }
            result = 0;
            break;
        }
        if (key == cancelEvent || key == KEY_ESCAPE || _game_user_wants_to_quit != 0) {
            result = 1;
            break;
        }
        if (key == detailsEvent) {
            if (!creation) {
                if (characterEditorShowDerivedRecord()) break;
            } else {
                characterEditorShowOptions();
            }
            redraw = true;
            sharedFpsLimiter.throttle();
            continue;
        }
        if (creation && key == nameEvent) {
            characterEditorEditName();
            redraw = true;
        }
        const bool add = key >= addStatEvent && key < addStatEvent + rows;
        const bool sub = key >= subStatEvent && key < subStatEvent + rows;
        if (creation && (add || sub)) {
            const int row = key - (add ? addStatEvent : subStatEvent);
            key = rowEvent + row;
            if (tab == 0) {
                const int value = critterGetBaseStatWithTraitModifier(gDude, row)
                    + critterGetBonusStat(gDude, row);
                if (add && gCharacterEditorRemainingCharacterPoints > 0 && value < 10
                    && critterIncBaseStat(gDude, row) == 0) {
                    --gCharacterEditorRemainingCharacterPoints;
                } else if (sub && critterDecBaseStat(gDude, row) == 0) {
                    ++gCharacterEditorRemainingCharacterPoints;
                }
                critterUpdateDerivedStats(gDude);
            }
        }
        if (key >= tabEvent && key < tabEvent + tabCount) {
            tab = key - tabEvent;
            first = selected = 0;
            redraw = true;
        } else if (key >= rowEvent && key < rowEvent + rows && first + key - rowEvent < total) {
            selected = first + key - rowEvent;
            redraw = true;
        } else if ((key == prevEvent || key == KEY_ARROW_UP) && first > 0) {
            first = std::max(0, first - rows);
            selected = first;
            redraw = true;
        } else if ((key == nextEvent || key == KEY_ARROW_DOWN) && first + rows < total) {
            first += rows;
            selected = first;
            redraw = true;
        } else if (key == upgradeEvent && creation && tab != 0) {
            if (tab == 1) {
                characterEditorToggleTaggedSkill(skillPick);
            } else {
                characterEditorToggleOptionalTrait(selected);
            }
            redraw = true;
        } else if (key == upgradeEvent && perkChoices > 0) {
            windowHide(win);
            if (perkDialogShow() == 1) {
                gCharacterEditorHasFreePerk = 0;
                critterUpdateDerivedStats(gDude);
                refreshPerks();
                first = selected = 0;
            }
            windowShow(win);
            redraw = true;
        } else if (key == upgradeEvent && !creation && canUpgrade) {
            skillAdd(gDude, skillPick);
            redraw = true;
        }
        sharedFpsLimiter.throttle();
    }
    windowDestroy(win);
    fontSetCurrent(oldFont);
    if (result == -1 || result == 2) {
        if (creation) {
            characterEditorDrawBigNumber(126, 282, 0, gCharacterEditorRemainingCharacterPoints, 0, gCharacterEditorWindow);
        }
        characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
        characterEditorDrawDerivedStats();
        characterEditorDrawSkills(0);
        characterEditorDrawPcStats();
        windowRefresh(gCharacterEditorWindow);
    }
    return result;
}

// Full-screen creation sheet: classic arrangement, slate panels, amber values.
static int characterEditorShowCreationBoard()
{
    constexpr int nameEvent = 19100;
    constexpr int ageEvent = 19101;
    constexpr int maleEvent = 19102;
    constexpr int femaleEvent = 19103;
    constexpr int cancelEvent = 19104;
    constexpr int optionsEvent = 19105;
    constexpr int doneEvent = 19106;
    constexpr int statEvent = 19110;
    constexpr int subEvent = 19120;
    constexpr int addEvent = 19130;
    constexpr int skillEvent = 19140;
    constexpr int traitEvent = 19170;

    const int width = screenGetWidth();
    const int height = screenGetHeight();
    if (width < 640 || height < 480) {
        return -1;
    }
    const int win = windowCreate(0, 0, width, height, 0, WINDOW_MODAL | WINDOW_HIDDEN);
    if (win == -1) {
        return -1;
    }
    auto* pixels = windowGetBuffer(win);
    if (pixels == nullptr) {
        windowDestroy(win);
        return -1;
    }

    struct Box {
        int x, y, w, h;
    };
    const auto sx = [&](int v) { return v * width / 1280; };
    const auto sy = [&](int v) { return v * height / 720; };
    const auto box = [&](int x, int y, int w, int h) {
        return Box{sx(x), sy(y), std::max(8, sx(w)), std::max(8, sy(h))};
    };

    const Box nameBox = box(24, 36, 300, 52);
    const Box ageBox = box(332, 36, 120, 52);
    const Box maleBox = box(460, 36, 130, 52);
    const Box femaleBox = box(598, 36, 130, 52);
    const Box pointsBox = box(740, 36, 250, 52);
    const Box tagsBox = box(1000, 36, 256, 52);
    Box statBoxes[PRIMARY_STAT_COUNT];
    Box subBoxes[PRIMARY_STAT_COUNT];
    Box addBoxes[PRIMARY_STAT_COUNT];
    for (int i = 0; i < PRIMARY_STAT_COUNT; ++i) {
        const int y = 116 + i * 58;
        statBoxes[i] = box(24, y, 250, 52);
        subBoxes[i] = box(287, y, 76, 52);
        addBoxes[i] = box(370, y, 76, 52);
    }
    Box derivedBoxes[12];
    const int derivedCount = 1 + EDITOR_DERIVED_STAT_COUNT;
    for (int i = 0; i < derivedCount; ++i) {
        const int col = i % 2;
        const int row = i / 2;
        derivedBoxes[i] = box(470 + col * 200, 116 + row * 48, 192, 42);
    }
    const Box cardBox = box(880, 116, 376, 156);
    Box traitBoxes[TRAIT_COUNT];
    for (int i = 0; i < TRAIT_COUNT; ++i) {
        const int col = i % 2;
        const int row = i / 2;
        traitBoxes[i] = box(880 + col * 188, 302 + row * 28, 182, 25);
    }
    Box skillBoxes[SKILL_COUNT];
    int shownSkill = 0;
    for (int i = 0; i < SKILL_COUNT; ++i) {
        if (!skillIsShown(i)) {
            skillBoxes[i] = box(-2000, -2000, 1, 1);
            continue;
        }
        const int col = shownSkill % 6;
        const int row = shownSkill / 6;
        ++shownSkill;
        skillBoxes[i] = box(24 + col * 206, 548 + row * 36, 198, 32);
    }
    const Box cancelBox = box(24, 664, 180, 48);
    const Box optionsBox = box(214, 664, 180, 48);
    const Box doneBox = box(1076, 664, 180, 48);

    std::array<std::array<uint8_t, 4>, 256> colors{};
    const auto rgb = [&](int r, int g, int b) {
        const auto index = _colorTable[(r << 10) | (g << 5) | b];
        colors[index] = {static_cast<uint8_t>(r * 255 / 31),
            static_cast<uint8_t>(g * 255 / 31), static_cast<uint8_t>(b * 255 / 31), 255};
        return index;
    };
    const int bg = rgb(3, 4, 5);
    const int panel = rgb(5, 6, 7);
    const int deep = rgb(2, 3, 4);
    const int edge = rgb(8, 12, 13);
    const int ink = rgb(28, 29, 29);
    const int muted = rgb(20, 23, 24);
    const int amber = rgb(31, 25, 13);
    const int amberEdge = rgb(31, 22, 8);
    const int selectFill = rgb(4, 7, 8);
    const int tagFill = rgb(9, 6, 3);
    const int traitFill = rgb(6, 8, 10);
    const int traitEdge = rgb(17, 23, 26);
    const int maleFill = rgb(6, 9, 11);
    const int doneFill = rgb(15, 10, 4);
    const int cancelFill = rgb(3, 3, 3);

    const auto fill = [&](int x, int y, int w, int h, int color) {
        if (w < 1 || h < 1) return;
        if (x < 0) { w += x; x = 0; }
        if (y < 0) { h += y; y = 0; }
        if (x >= width || y >= height) return;
        if (x + w > width) w = width - x;
        if (y + h > height) h = height - y;
        if (w < 1 || h < 1) return;
        bufferFill(pixels + y * width + x, w, h, width, color);
    };
    const auto frame = [&](const Box& area, int fillColor, int outline) {
        fill(area.x, area.y, area.w, area.h, outline);
        fill(area.x + 2, area.y + 2, area.w - 4, area.h - 4, fillColor);
        const int radius = 4;
        for (int cy = 0; cy < radius; ++cy) {
            for (int cx = 0; cx < radius; ++cx) {
                if (cx * cx + cy * cy <= radius) continue;
                const int corners[4][2] = {
                    {area.x + cx, area.y + cy},
                    {area.x + area.w - 1 - cx, area.y + cy},
                    {area.x + cx, area.y + area.h - 1 - cy},
                    {area.x + area.w - 1 - cx, area.y + area.h - 1 - cy},
                };
                for (const auto& corner : corners) {
                    if (corner[0] >= 0 && corner[1] >= 0 && corner[0] < width && corner[1] < height) {
                        pixels[corner[1] * width + corner[0]] = bg;
                    }
                }
            }
        }
    };
    const auto textIn = [&](const Box& area, const char* value, int color, bool center) {
        if (value == nullptr || area.w < 8 || area.h < fontGetLineHeight()) return;
        const int textWidth = fontGetStringWidth(value);
        int x = center ? area.x + std::max(2, (area.w - textWidth) / 2) : area.x + 6;
        const int y = area.y + std::max(0, (area.h - fontGetLineHeight()) / 2);
        if (x < area.x + 2) x = area.x + 2;
        if (x < 0 || y < 0 || x >= width || y >= height) return;
        fontDrawText(pixels + y * width + x, value, std::max(1, area.x + area.w - x - 4), width, color);
    };
    const auto hit = [&](const Box& area, int code) {
        return buttonCreate(win, area.x, area.y, area.w, area.h, -1, -1, -1, code,
            nullptr, nullptr, nullptr, 0) != -1;
    };

    bool registered = hit(nameBox, nameEvent) && hit(ageBox, ageEvent)
        && hit(maleBox, maleEvent) && hit(femaleBox, femaleEvent)
        && hit(cancelBox, cancelEvent) && hit(optionsBox, optionsEvent) && hit(doneBox, doneEvent);
    for (int i = 0; i < PRIMARY_STAT_COUNT && registered; ++i) {
        registered = hit(statBoxes[i], statEvent + i)
            && hit(subBoxes[i], subEvent + i)
            && hit(addBoxes[i], addEvent + i);
    }
    for (int i = 0; i < SKILL_COUNT && registered; ++i) {
        if (!skillIsShown(i)) continue;
        registered = hit(skillBoxes[i], skillEvent + i);
    }
    for (int i = 0; i < TRAIT_COUNT && registered; ++i) {
        registered = hit(traitBoxes[i], traitEvent + i);
    }
    if (!registered) {
        windowDestroy(win);
        return -1;
    }

    if (gCharacterEditorWindow != -1) {
        windowHide(gCharacterEditorWindow);
    }
    const int oldFont = fontGetCurrent();
    int focus = 0;
    int focusIndex = 0;
    int result = -1;
    bool redraw = true;
    windowShow(win);
    while (result == -1 && _game_user_wants_to_quit == 0) {
        sharedFpsLimiter.mark();
        const bool male = critterGetStat(gDude, STAT_GENDER) == 0;
        const auto tagged = [&](int skill) {
            return std::find(gCharacterEditorTempTaggedSkills,
                gCharacterEditorTempTaggedSkills + NUM_TAGGED_SKILLS, skill)
                != gCharacterEditorTempTaggedSkills + NUM_TAGGED_SKILLS;
        };
        const auto chosen = [&](int trait) {
            return trait == gCharacterEditorTempTraits[0] || trait == gCharacterEditorTempTraits[1];
        };
        if (redraw) {
            fill(0, 0, width, height, bg);
            fontSetCurrent(103);
            frame(nameBox, panel, edge);
            const char* who = critterGetName(gDude);
            char nameText[64];
            snprintf(nameText, sizeof(nameText), "Name  %s", who != nullptr && who[0] != '\0' ? who : "None");
            textIn(nameBox, nameText, ink, true);
            frame(ageBox, panel, edge);
            char ageText[32];
            snprintf(ageText, sizeof(ageText), "Age  %d", critterGetStat(gDude, STAT_AGE));
            textIn(ageBox, ageText, ink, true);
            frame(maleBox, male ? maleFill : panel, male ? amberEdge : edge);
            textIn(maleBox, "Male", ink, true);
            frame(femaleBox, male ? panel : maleFill, male ? edge : amberEdge);
            textIn(femaleBox, "Female", ink, true);
            frame(pointsBox, deep, edge);
            char summary[64];
            snprintf(summary, sizeof(summary), "%d character points", gCharacterEditorRemainingCharacterPoints);
            textIn(pointsBox, summary, amber, true);
            int traitsLeft = 2;
            if (gCharacterEditorTempTraits[0] != -1) --traitsLeft;
            if (gCharacterEditorTempTraits[1] != -1) --traitsLeft;
            frame(tagsBox, deep, edge);
            snprintf(summary, sizeof(summary), "%d tags    %d traits", gCharacterEditorTaggedSkillCount, traitsLeft);
            textIn(tagsBox, summary, amber, true);

            fontSetCurrent(101);
            fontDrawText(pixels + sy(98) * width + sx(24), "SPECIAL", 120, width, muted);
            fontDrawText(pixels + sy(98) * width + sx(470), "DERIVED", 120, width, muted);
            fontDrawText(pixels + sy(282) * width + sx(880), "OPTIONAL TRAITS", 200, width, muted);
            fontDrawText(pixels + sy(530) * width + sx(24), "TAG SKILLS", 160, width, muted);

            fontSetCurrent(103);
            for (int i = 0; i < PRIMARY_STAT_COUNT; ++i) {
                const bool selected = focus == 0 && focusIndex == i;
                frame(statBoxes[i], selected ? selectFill : panel, selected ? amberEdge : edge);
                textIn(Box{statBoxes[i].x, statBoxes[i].y, subBoxes[i].x - sx(74) - statBoxes[i].x, statBoxes[i].h}, statGetName(i), ink, false);
                char value[8];
                snprintf(value, sizeof(value), "%d", critterGetStat(gDude, i));
                Box valueBox{subBoxes[i].x - sx(70), statBoxes[i].y, sx(64), statBoxes[i].h};
                textIn(valueBox, value, amber, true);
                frame(subBoxes[i], deep, edge);
                textIn(subBoxes[i], "-", ink, true);
                frame(addBoxes[i], deep, edge);
                textIn(addBoxes[i], "+", ink, true);
            }

            fontSetCurrent(101);
            for (int i = 0; i < derivedCount; ++i) {
                const int stat = i == 0 ? STAT_MAXIMUM_HIT_POINTS : gCharacterEditorDerivedStatsMap[i - 1];
                const bool percent = stat == STAT_DAMAGE_RESISTANCE || stat == STAT_POISON_RESISTANCE
                    || stat == STAT_RADIATION_RESISTANCE || stat == STAT_CRITICAL_CHANCE;
                frame(derivedBoxes[i], deep, edge);
                textIn(Box{derivedBoxes[i].x, derivedBoxes[i].y, derivedBoxes[i].w - sx(60), derivedBoxes[i].h}, statGetName(stat), muted, false);
                char value[16];
                snprintf(value, sizeof(value), percent ? "%d%%" : "%d", critterGetStat(gDude, stat));
                Box valueBox{derivedBoxes[i].x + derivedBoxes[i].w - sx(56), derivedBoxes[i].y, sx(50), derivedBoxes[i].h};
                textIn(valueBox, value, amber, true);
            }

            frame(cardBox, deep, edge);
            const char* title = focus == 0 ? statGetName(focusIndex)
                : focus == 1 ? skillGetName(focusIndex) : traitGetName(focusIndex);
            const char* description = focus == 0 ? statGetDescription(focusIndex)
                : focus == 1 ? skillGetDescription(focusIndex) : traitGetDescription(focusIndex);
            fontSetCurrent(103);
            textIn(Box{cardBox.x + 8, cardBox.y + 6, cardBox.w - 16, sy(28)}, title, amber, false);
            fontSetCurrent(101);
            short breaks[WORD_WRAP_MAX_COUNT];
            short count = 0;
            if (description != nullptr && wordWrap(description, cardBox.w - sx(36), breaks, &count) == 0) {
                const int lineHeight = fontGetLineHeight() + 3;
                int y = cardBox.y + sy(40);
                for (int i = 0; i + 1 < count && y + lineHeight < cardBox.y + cardBox.h - 4; ++i, y += lineHeight) {
                    char line[160];
                    snprintf(line, sizeof(line), "%.*s", breaks[i + 1] - breaks[i], description + breaks[i]);
                    textIn(Box{cardBox.x + 8, y, cardBox.w - 16, lineHeight}, line, ink, false);
                }
            }

            for (int i = 0; i < TRAIT_COUNT; ++i) {
                const bool on = chosen(i);
                frame(traitBoxes[i], on ? traitFill : deep, on ? traitEdge : edge);
                fontSetCurrent(101);
                textIn(traitBoxes[i], traitGetName(i), on ? ink : muted, false);
            }
            for (int i = 0; i < SKILL_COUNT; ++i) {
                if (!skillIsShown(i)) continue;
                const bool on = tagged(i);
                frame(skillBoxes[i], on ? tagFill : panel, on ? amberEdge : edge);
                fontSetCurrent(101);
                textIn(Box{skillBoxes[i].x, skillBoxes[i].y, skillBoxes[i].w - sx(56), skillBoxes[i].h}, skillGetName(i), ink, false);
                char value[16];
                snprintf(value, sizeof(value), on ? "TAG" : "%d%%", skillGetValue(gDude, i));
                Box valueBox{skillBoxes[i].x + skillBoxes[i].w - sx(52), skillBoxes[i].y, sx(48), skillBoxes[i].h};
                textIn(valueBox, value, on ? amber : muted, true);
            }

            frame(cancelBox, cancelFill, edge);
            frame(optionsBox, panel, edge);
            frame(doneBox, doneFill, amberEdge);
            fontSetCurrent(103);
            textIn(cancelBox, "Cancel", ink, true);
            textIn(optionsBox, "Options", ink, true);
            textIn(doneBox, "Done", ink, true);
            if (width <= 1024 && height <= 768) {
                std::vector<::maine::hd_ui::Pixel> artwork(static_cast<size_t>(width) * height);
                for (size_t i = 0; i < artwork.size(); ++i) {
                    auto& pixel = artwork[i];
                    pixel.expected = pixels[i];
                    const auto& color = colors[pixels[i]];
                    for (int sample = 0; sample < 4; ++sample) {
                        std::copy(color.begin(), color.end(), pixel.rgba + 4 * sample);
                    }
                }
                ::maine::hd_ui::put(win, width, height, 0, 0, width, height, artwork);
            }
            windowRefresh(win);
            redraw = false;
        }
        renderPresent();

        int key = inputGetInput();
        if (key == cancelEvent || key == KEY_ESCAPE) {
            result = 1;
        } else if (key == doneEvent || key == KEY_RETURN) {
            const auto prompt = [](const char* title, const char* body, int flags = 0) {
                const char* lines[] = {body};
                soundPlayFile("iisxxxx1");
                return showDialogBox(title, lines, 1, 192, 126,
                    _colorTable[32328], nullptr, _colorTable[32328], flags);
            };
            if (gCharacterEditorRemainingCharacterPoints != 0) {
                prompt("Unspent attribute points", "Assign your remaining points before continuing.");
                redraw = true;
            } else if (gCharacterEditorTaggedSkillCount > 0) {
                prompt("Choose your tagged skills", "Tag the remaining skills before continuing.");
                redraw = true;
            } else if (_is_supper_bonus()) {
                prompt("Attribute limit exceeded", "Adjust your attributes before continuing.");
                redraw = true;
            } else if (compat_stricmp(critterGetName(gDude), "None") == 0) {
                if (prompt("No name entered", "Continue with the default name?", DIALOG_BOX_YES_NO) == 0) {
                    redraw = true;
                } else {
                    result = 0;
                }
            } else {
                soundPlayFile("ib1p1xx1");
                result = 0;
            }
        } else if (key == nameEvent) {
            characterEditorEditName();
            redraw = true;
        } else if (key == ageEvent) {
            characterEditorEditAge();
            redraw = true;
        } else if (key == maleEvent || key == femaleEvent) {
            if (critterSetBaseStat(gDude, STAT_GENDER, key == maleEvent ? 0 : 1) == 0) {
                _proto_dude_update_gender();
                critterUpdateDerivedStats(gDude);
            }
            redraw = true;
        } else if (key == optionsEvent) {
            characterEditorShowOptions();
            redraw = true;
        } else if (key >= statEvent && key < statEvent + PRIMARY_STAT_COUNT) {
            focus = 0;
            focusIndex = key - statEvent;
            redraw = true;
        } else if (key >= subEvent && key < subEvent + PRIMARY_STAT_COUNT) {
            const int stat = key - subEvent;
            focus = 0;
            focusIndex = stat;
            if (critterDecBaseStat(gDude, stat) == 0) {
                ++gCharacterEditorRemainingCharacterPoints;
                critterUpdateDerivedStats(gDude);
            }
            redraw = true;
        } else if (key >= addEvent && key < addEvent + PRIMARY_STAT_COUNT) {
            const int stat = key - addEvent;
            focus = 0;
            focusIndex = stat;
            const int value = critterGetBaseStatWithTraitModifier(gDude, stat) + critterGetBonusStat(gDude, stat);
            if (gCharacterEditorRemainingCharacterPoints > 0 && value < 10 && critterIncBaseStat(gDude, stat) == 0) {
                --gCharacterEditorRemainingCharacterPoints;
                critterUpdateDerivedStats(gDude);
            }
            redraw = true;
        } else if (key >= skillEvent && key < skillEvent + SKILL_COUNT) {
            focus = 1;
            focusIndex = key - skillEvent;
            characterEditorToggleTaggedSkill(focusIndex);
            redraw = true;
        } else if (key >= traitEvent && key < traitEvent + TRAIT_COUNT) {
            focus = 2;
            focusIndex = key - traitEvent;
            characterEditorToggleOptionalTrait(focusIndex);
            redraw = true;
        }
        sharedFpsLimiter.throttle();
    }
    windowDestroy(win);
    fontSetCurrent(oldFont);
    if (result == -1 && gCharacterEditorWindow != -1) {
        windowShow(gCharacterEditorWindow);
    }
    return result == -1 ? 1 : result;
}

// 0x431DF8
int characterEditorShow(bool isCreationMode)
{
    ScopedGameMode gm(!isCreationMode ? GameMode::kEditor : 0);

    char* messageListItemText;
    char line1[128];
    char line2[128];
    const char* lines[] = { line2 };

    gCharacterEditorIsCreationMode = isCreationMode;

    characterEditorSavePlayer();

    if (characterEditorWindowInit() == -1) {
        debugPrint("\n ** Error loading character editor data! **\n");
        return -1;
    }

    if (!gCharacterEditorIsCreationMode) {
        if (characterEditorUpdateLevel()) {
            critterUpdateDerivedStats(gDude);
            characterEditorDrawOptionalTraits();
            characterEditorDrawSkills(0);
            characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
            characterEditorDrawDerivedStats();
            characterEditorDrawCard();
        }
    }

    int rc = isCreationMode ? characterEditorShowCreationBoard() : characterEditorShowFieldRecord(false);
    if (rc == -1 && !isCreationMode && gCharacterEditorHasFreePerk) {
        if (perkDialogShow() == 1) gCharacterEditorHasFreePerk = 0;
    }
    while (rc == -1) {
        sharedFpsLimiter.mark();

        _frame_time = getTicks();
        int keyCode = inputGetInput();

        convertMouseWheelToArrowKey(&keyCode);

        bool done = false;
        if (keyCode == 500) {
            done = true;
        }

        if (keyCode == KEY_RETURN || keyCode == KEY_UPPERCASE_D || keyCode == KEY_LOWERCASE_D) {
            done = true;
            soundPlayFile("ib1p1xx1");
        }

        if (done) {
            if (gCharacterEditorIsCreationMode) {
                if (gCharacterEditorRemainingCharacterPoints != 0) {
                    soundPlayFile("iisxxxx1");

                    // You must use all character points
                    messageListItemText = editorMessage(118);
                    strcpy(line1, messageListItemText);

                    // before starting the game!
                    messageListItemText = editorMessage(119);
                    strcpy(line2, messageListItemText);

                    showDialogBox(line1, lines, 1, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);
                    windowRefresh(gCharacterEditorWindow);

                    rc = -1;
                    continue;
                }

                if (gCharacterEditorTaggedSkillCount > 0) {
                    soundPlayFile("iisxxxx1");

                    // You must select all tag skills
                    messageListItemText = editorMessage(142);
                    strcpy(line1, messageListItemText);

                    // before starting the game!
                    messageListItemText = editorMessage(143);
                    strcpy(line2, messageListItemText);

                    showDialogBox(line1, lines, 1, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);
                    windowRefresh(gCharacterEditorWindow);

                    rc = -1;
                    continue;
                }

                if (_is_supper_bonus()) {
                    soundPlayFile("iisxxxx1");

                    // All stats must be between 1 and 10
                    messageListItemText = editorMessage(157);
                    strcpy(line1, messageListItemText);

                    // before starting the game!
                    messageListItemText = editorMessage(158);
                    strcpy(line2, messageListItemText);

                    showDialogBox(line1, lines, 1, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);
                    windowRefresh(gCharacterEditorWindow);

                    rc = -1;
                    continue;
                }

                if (compat_stricmp(critterGetName(gDude), "None") == 0) {
                    soundPlayFile("iisxxxx1");

                    // Warning: You haven't changed your player
                    messageListItemText = editorMessage(160);
                    strcpy(line1, messageListItemText);

                    // name. Use this character any way?
                    messageListItemText = editorMessage(161);
                    strcpy(line2, messageListItemText);

                    if (showDialogBox(line1, lines, 1, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], DIALOG_BOX_YES_NO) == 0) {
                        windowRefresh(gCharacterEditorWindow);

                        rc = -1;
                        continue;
                    }
                }
            }

            windowRefresh(gCharacterEditorWindow);
            rc = 0;
        } else if (keyCode == KEY_CTRL_Q || keyCode == KEY_CTRL_X || keyCode == KEY_F10) {
            showQuitConfirmationDialog();
            windowRefresh(gCharacterEditorWindow);
        } else if (keyCode == 502 || keyCode == KEY_ESCAPE || keyCode == KEY_UPPERCASE_C || keyCode == KEY_LOWERCASE_C || _game_user_wants_to_quit != 0) {
            windowRefresh(gCharacterEditorWindow);
            rc = 1;
        } else if (gCharacterEditorIsCreationMode && (keyCode == 517 || keyCode == KEY_UPPERCASE_N || keyCode == KEY_LOWERCASE_N)) {
            characterEditorEditName();
            windowRefresh(gCharacterEditorWindow);
        } else if (gCharacterEditorIsCreationMode && (keyCode == 519 || keyCode == KEY_UPPERCASE_A || keyCode == KEY_LOWERCASE_A)) {
            characterEditorEditAge();
            windowRefresh(gCharacterEditorWindow);
        } else if (gCharacterEditorIsCreationMode && (keyCode == 520 || keyCode == KEY_UPPERCASE_S || keyCode == KEY_LOWERCASE_S)) {
            characterEditorEditGender();
            windowRefresh(gCharacterEditorWindow);
        } else if (gCharacterEditorIsCreationMode && (keyCode >= 503 && keyCode < 517)) {
            characterEditorAdjustPrimaryStat(keyCode);
            windowRefresh(gCharacterEditorWindow);
        } else if ((gCharacterEditorIsCreationMode && (keyCode == 501 || keyCode == KEY_UPPERCASE_O || keyCode == KEY_LOWERCASE_O))
            || (!gCharacterEditorIsCreationMode && (keyCode == 501 || keyCode == KEY_UPPERCASE_P || keyCode == KEY_LOWERCASE_P))) {
            characterEditorShowOptions();
            windowRefresh(gCharacterEditorWindow);
        } else if (keyCode >= 525 && keyCode < 535) {
            characterEditorHandleInfoButtonPressed(keyCode);
            windowRefresh(gCharacterEditorWindow);
        } else {
            switch (keyCode) {
            case KEY_TAB:
                if (characterEditorSelectedItem >= 0 && characterEditorSelectedItem < 7) {
                    characterEditorSelectedItem = gCharacterEditorIsCreationMode ? 82 : 7;
                } else if (characterEditorSelectedItem >= 7 && characterEditorSelectedItem < 9) {
                    if (gCharacterEditorIsCreationMode) {
                        characterEditorSelectedItem = 82;
                    } else {
                        characterEditorSelectedItem = 10;
                        characterEditorWindowSelectedFolder = 0;
                    }
                } else if (characterEditorSelectedItem >= 10 && characterEditorSelectedItem < 43) {
                    switch (characterEditorWindowSelectedFolder) {
                    case EDITOR_FOLDER_PERKS:
                        characterEditorSelectedItem = 10;
                        characterEditorWindowSelectedFolder = EDITOR_FOLDER_KARMA;
                        break;
                    case EDITOR_FOLDER_KARMA:
                        characterEditorSelectedItem = 10;
                        characterEditorWindowSelectedFolder = EDITOR_FOLDER_KILLS;
                        break;
                    case EDITOR_FOLDER_KILLS:
                        characterEditorSelectedItem = 43;
                        break;
                    }
                } else if (characterEditorSelectedItem >= 43 && characterEditorSelectedItem < 51) {
                    characterEditorSelectedItem = 51;
                } else if (characterEditorSelectedItem >= 51 && characterEditorSelectedItem < 61) {
                    characterEditorSelectedItem = 61;
                } else if (characterEditorSelectedItem >= 61 && characterEditorSelectedItem < 82) {
                    characterEditorSelectedItem = 0;
                } else if (characterEditorSelectedItem >= 82 && characterEditorSelectedItem < 98) {
                    characterEditorSelectedItem = 43;
                }
                characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
                characterEditorDrawOptionalTraits();
                characterEditorDrawSkills(0);
                characterEditorDrawPcStats();
                characterEditorDrawFolders();
                characterEditorDrawDerivedStats();
                characterEditorDrawCard();
                windowRefresh(gCharacterEditorWindow);
                break;
            case KEY_ARROW_LEFT:
            case KEY_MINUS:
            case KEY_UPPERCASE_J:
                if (characterEditorSelectedItem >= 0 && characterEditorSelectedItem < 7) {
                    if (gCharacterEditorIsCreationMode) {
                        _win_button_press_and_release(gCharacterEditorPrimaryStatMinusBtns[characterEditorSelectedItem]);
                        windowRefresh(gCharacterEditorWindow);
                    }
                } else if (characterEditorSelectedItem >= 61 && characterEditorSelectedItem < 79) {
                    if (gCharacterEditorIsCreationMode) {
                        _win_button_press_and_release(gCharacterEditorTagSkillBtns[characterEditorSelectedItem - 61]);
                        windowRefresh(gCharacterEditorWindow);
                    } else {
                        characterEditorHandleAdjustSkillButtonPressed(keyCode);
                        windowRefresh(gCharacterEditorWindow);
                    }
                } else if (characterEditorSelectedItem >= 82 && characterEditorSelectedItem < 98) {
                    if (gCharacterEditorIsCreationMode) {
                        _win_button_press_and_release(gCharacterEditorOptionalTraitBtns[characterEditorSelectedItem - 82]);
                        windowRefresh(gCharacterEditorWindow);
                    }
                }
                break;
            case KEY_ARROW_RIGHT:
            case KEY_PLUS:
            case KEY_UPPERCASE_N:
                if (characterEditorSelectedItem >= 0 && characterEditorSelectedItem < 7) {
                    if (gCharacterEditorIsCreationMode) {
                        _win_button_press_and_release(gCharacterEditorPrimaryStatPlusBtns[characterEditorSelectedItem]);
                        windowRefresh(gCharacterEditorWindow);
                    }
                } else if (characterEditorSelectedItem >= 61 && characterEditorSelectedItem < 79) {
                    if (gCharacterEditorIsCreationMode) {
                        _win_button_press_and_release(gCharacterEditorTagSkillBtns[characterEditorSelectedItem - 61]);
                        windowRefresh(gCharacterEditorWindow);
                    } else {
                        characterEditorHandleAdjustSkillButtonPressed(keyCode);
                        windowRefresh(gCharacterEditorWindow);
                    }
                } else if (characterEditorSelectedItem >= 82 && characterEditorSelectedItem < 98) {
                    if (gCharacterEditorIsCreationMode) {
                        _win_button_press_and_release(gCharacterEditorOptionalTraitBtns[characterEditorSelectedItem - 82]);
                        windowRefresh(gCharacterEditorWindow);
                    }
                }
                break;
            case KEY_ARROW_UP:
                if (characterEditorSelectedItem >= 10 && characterEditorSelectedItem < 43) {
                    if (characterEditorSelectedItem == 10) {
                        if (gCharacterEditorFolderViewTopLine > 0) {
                            characterEditorFolderViewScroll(-1);
                            characterEditorSelectedItem--;
                            characterEditorDrawFolders();
                            characterEditorDrawCard();
                        }
                    } else {
                        characterEditorSelectedItem--;
                        characterEditorDrawFolders();
                        characterEditorDrawCard();
                    }

                    windowRefresh(gCharacterEditorWindow);
                } else {
                    switch (characterEditorSelectedItem) {
                    case 0:
                        characterEditorSelectedItem = 6;
                        break;
                    case 7:
                        characterEditorSelectedItem = 9;
                        break;
                    case 43:
                        characterEditorSelectedItem = 50;
                        break;
                    case 51:
                        characterEditorSelectedItem = 60;
                        break;
                    case 61:
                        characterEditorSelectedItem = 78;
                        break;
                    case 82:
                        characterEditorSelectedItem = 97;
                        break;
                    default:
                        characterEditorSelectedItem -= 1;
                        break;
                    }

                    if (characterEditorSelectedItem >= 61 && characterEditorSelectedItem < 79) {
                        gCharacterEditorCurrentSkill = characterEditorSelectedItem - 61;
                    }

                    characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
                    characterEditorDrawOptionalTraits();
                    characterEditorDrawSkills(0);
                    characterEditorDrawPcStats();
                    characterEditorDrawFolders();
                    characterEditorDrawDerivedStats();
                    characterEditorDrawCard();
                    windowRefresh(gCharacterEditorWindow);
                }
                break;
            case KEY_ARROW_DOWN:
                if (characterEditorSelectedItem >= 10 && characterEditorSelectedItem < 43) {
                    if (characterEditorSelectedItem - 10 < gCharacterEditorFolderViewCurrentLine - gCharacterEditorFolderViewTopLine) {
                        if (characterEditorSelectedItem - 10 == gCharacterEditorFolderViewMaxLines - 1) {
                            characterEditorFolderViewScroll(1);
                        }

                        characterEditorSelectedItem++;

                        characterEditorDrawFolders();
                        characterEditorDrawCard();
                    }

                    windowRefresh(gCharacterEditorWindow);
                } else {
                    switch (characterEditorSelectedItem) {
                    case 6:
                        characterEditorSelectedItem = 0;
                        break;
                    case 9:
                        characterEditorSelectedItem = 7;
                        break;
                    case 50:
                        characterEditorSelectedItem = 43;
                        break;
                    case 60:
                        characterEditorSelectedItem = 51;
                        break;
                    case 78:
                        characterEditorSelectedItem = 61;
                        break;
                    case 97:
                        characterEditorSelectedItem = 82;
                        break;
                    default:
                        characterEditorSelectedItem += 1;
                        break;
                    }

                    if (characterEditorSelectedItem >= 61 && characterEditorSelectedItem < 79) {
                        gCharacterEditorCurrentSkill = characterEditorSelectedItem - 61;
                    }

                    characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
                    characterEditorDrawOptionalTraits();
                    characterEditorDrawSkills(0);
                    characterEditorDrawPcStats();
                    characterEditorDrawFolders();
                    characterEditorDrawDerivedStats();
                    characterEditorDrawCard();
                    windowRefresh(gCharacterEditorWindow);
                }
                break;
            case 521:
            case 523:
                characterEditorHandleAdjustSkillButtonPressed(keyCode);
                windowRefresh(gCharacterEditorWindow);
                break;
            case 535:
                characterEditorHandleFolderButtonPressed();
                windowRefresh(gCharacterEditorWindow);
                break;
            case 17000:
                characterEditorFolderViewScroll(-1);
                windowRefresh(gCharacterEditorWindow);
                break;
            case 17001:
                characterEditorFolderViewScroll(1);
                windowRefresh(gCharacterEditorWindow);
                break;
            default:
                if (gCharacterEditorIsCreationMode && (keyCode >= 536 && keyCode < 554)) {
                    characterEditorToggleTaggedSkill(keyCode - 536);
                    windowRefresh(gCharacterEditorWindow);
                } else if (gCharacterEditorIsCreationMode && (keyCode >= 555 && keyCode < 571)) {
                    characterEditorToggleOptionalTrait(keyCode - 555);
                    windowRefresh(gCharacterEditorWindow);
                } else {
                    if (keyCode == 390) {
                        takeScreenshot();
                    }

                    windowRefresh(gCharacterEditorWindow);
                }
            }
        }

        renderPresent();
        sharedFpsLimiter.throttle();
    }

    if (rc == 0) {
        if (isCreationMode) {
            _proto_dude_update_gender();
            paletteFadeTo(gPaletteBlack);
        }
    }

    characterEditorWindowFree();

    if (rc == 1) {
        characterEditorRestorePlayer();
    }

    if (dudeHasState(DUDE_STATE_LEVEL_UP_AVAILABLE)) {
        dudeDisableState(DUDE_STATE_LEVEL_UP_AVAILABLE);
    }

    interfaceRenderHitPoints(false);

    return rc;
}

// 0x4329EC
static int characterEditorWindowInit()
{
    int i;
    int v1;
    int v3;
    char* str;
    int len;
    int btn;
    int x;
    int y;
    char perks[32];
    char karma[32];
    char kills[32];

    gCharacterEditorOldFont = fontGetCurrent();
    gCharacterEditorOldTaggedSkillCount = 0;
    gCharacterEditorIsoWasEnabled = 0;
    gPerkDialogCardFrmId = -1;
    gCharacterEditorCardFrmId = -1;
    gPerkDialogCardDrawn = false;
    gCharacterEditorCardDrawn = false;
    gCharacterEditorIsSkillsFirstDraw = 1;
    gPerkDialogCardTitle[0] = '\0';
    gCharacterEditorCardTitle[0] = '\0';

    fontSetCurrent(101);

    gCharacterEditorSkillValueAdjustmentSliderY = gCharacterEditorCurrentSkill * (fontGetLineHeight() + 1) + 27;

    // skills
    skillsGetTagged(gCharacterEditorTempTaggedSkills, NUM_TAGGED_SKILLS);

    v1 = 0;
    for (i = 3; i >= 0; i--) {
        if (gCharacterEditorTempTaggedSkills[i] != -1) {
            break;
        }

        v1++;
    }

    if (gCharacterEditorIsCreationMode) {
        v1--;
    }

    gCharacterEditorTaggedSkillCount = v1;

    // traits
    traitsGetSelected(&(gCharacterEditorTempTraits[0]), &(gCharacterEditorTempTraits[1]));

    v3 = 0;
    for (i = 1; i >= 0; i--) {
        if (gCharacterEditorTempTraits[i] != -1) {
            break;
        }

        v3++;
    }

    gCharacterEditorTempTraitCount = v3;

    if (!gCharacterEditorIsCreationMode) {
        gCharacterEditorIsoWasEnabled = isoDisable();
    }

    colorCycleDisable();
    gameMouseSetCursor(MOUSE_CURSOR_ARROW);

    if (!messageListInit(&gCharacterEditorMessageList)) {
        return -1;
    }

    if (!maine::addUiMessages(gCharacterEditorMessageList, maine::editorMenuMessages)) {
        return -1;
    }

    if (karmaInit() == -1) {
        return -1;
    }

    if (genericReputationInit() == -1) {
        return -1;
    }

    // SFALL: Custom karma folder.
    customKarmaFolderInit();

    // SFALL: Custom town reputation.
    customTownReputationInit();

    soundContinueAll();

    editorBuildBackground();
    editorBuildGraphics();

    for (i = 0; i < EDITOR_GRAPHIC_COUNT; i++) {
        if (gCharacterEditorFrmShouldCopy[i]) {
            gCharacterEditorFrmCopy[i] = (unsigned char*)internal_malloc(_editorFrmImages[i].getWidth() * _editorFrmImages[i].getHeight());
            if (gCharacterEditorFrmCopy[i] == nullptr) {
                break;
            }
            memcpy(gCharacterEditorFrmCopy[i], _editorFrmImages[i].getData(), _editorFrmImages[i].getWidth() * _editorFrmImages[i].getHeight());
        } else {
            gCharacterEditorFrmCopy[i] = (unsigned char*)-1;
        }
    }

    if (i != EDITOR_GRAPHIC_COUNT) {
        while (--i >= 0) {
            if (gCharacterEditorFrmShouldCopy[i]) {
                internal_free(gCharacterEditorFrmCopy[i]);
            }
        }

        for (i = 0; i < EDITOR_GRAPHIC_COUNT; i++) {
            _editorFrmImages[i].unlock();
        }

        _editorBackgroundFrmImage.unlock();

        messageListFree(&gCharacterEditorMessageList);
        if (gCharacterEditorIsoWasEnabled) {
            isoEnable();
        }

        colorCycleEnable();
        gameMouseSetCursor(MOUSE_CURSOR_ARROW);

        return -1;
    }

    int editorWindowX = (screenGetWidth() - EDITOR_WINDOW_WIDTH) / 2;
    int editorWindowY = (screenGetHeight() - EDITOR_WINDOW_HEIGHT) / 2;
    gCharacterEditorWindow = windowCreate(editorWindowX,
        editorWindowY,
        EDITOR_WINDOW_WIDTH,
        EDITOR_WINDOW_HEIGHT,
        256,
        WINDOW_MODAL | WINDOW_DONT_MOVE_TOP);
    if (gCharacterEditorWindow == -1) {
        for (i = 0; i < EDITOR_GRAPHIC_COUNT; i++) {
            if (gCharacterEditorFrmShouldCopy[i]) {
                internal_free(gCharacterEditorFrmCopy[i]);
            }
            _editorFrmImages[i].unlock();
        }

        _editorBackgroundFrmImage.unlock();

        messageListFree(&gCharacterEditorMessageList);
        if (gCharacterEditorIsoWasEnabled) {
            isoEnable();
        }

        colorCycleEnable();
        gameMouseSetCursor(MOUSE_CURSOR_ARROW);

        return -1;
    }

    gCharacterEditorWindowBuffer = windowGetBuffer(gCharacterEditorWindow);
    memcpy(gCharacterEditorWindowBuffer, _editorBackgroundFrmImage.getData(), 640 * 480);

    if (gCharacterEditorIsCreationMode) {
        fontSetCurrent(103);

        // CHAR POINTS
        str = editorMessage(116);
        fontDrawText(gCharacterEditorWindowBuffer + (286 * 640) + 14, str, 640, 640, _colorTable[18979]);
        characterEditorDrawBigNumber(126, 282, 0, gCharacterEditorRemainingCharacterPoints, 0, gCharacterEditorWindow);

        // OPTIONAL TRAITS
        str = editorMessage(139);
        fontDrawText(gCharacterEditorWindowBuffer + (326 * 640) + 52, str, 640, 640, _colorTable[18979]);
        characterEditorDrawBigNumber(522, 228, 0, gPerkDialogOptionCount, 0, gCharacterEditorWindow);

        // TAG SKILLS
        str = editorMessage(138);
        fontDrawText(gCharacterEditorWindowBuffer + (233 * 640) + 422, str, 640, 640, _colorTable[18979]);
        characterEditorDrawBigNumber(522, 228, 0, gCharacterEditorTaggedSkillCount, 0, gCharacterEditorWindow);
    } else {
        fontSetCurrent(103);

        str = editorMessage(109);
        strcpy(perks, str);

        str = editorMessage(110);
        strcpy(karma, str);

        str = editorMessage(111);
        strcpy(kills, str);

        // perks selected
        len = fontGetStringWidth(perks);
        fontDrawText(
            gCharacterEditorFrmCopy[46] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 61 - len / 2,
            perks,
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _colorTable[18979]);

        len = fontGetStringWidth(karma);
        fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 159 - len / 2,
            karma,
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _colorTable[14723]);

        len = fontGetStringWidth(kills);
        fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 257 - len / 2,
            kills,
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _colorTable[14723]);

        // karma selected
        len = fontGetStringWidth(perks);
        fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_KARMA_FOLDER_SELECTED] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 61 - len / 2,
            perks,
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _colorTable[14723]);

        len = fontGetStringWidth(karma);
        fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_KARMA_FOLDER_SELECTED] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 159 - len / 2,
            karma,
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _colorTable[18979]);

        len = fontGetStringWidth(kills);
        fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_KARMA_FOLDER_SELECTED] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 257 - len / 2,
            kills,
            _editorFrmImages[46].getWidth(),
            _editorFrmImages[46].getWidth(),
            _colorTable[14723]);

        // kills selected
        len = fontGetStringWidth(perks);
        fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_KILLS_FOLDER_SELECTED] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 61 - len / 2,
            perks,
            _editorFrmImages[46].getWidth(),
            _editorFrmImages[46].getWidth(),
            _colorTable[14723]);

        len = fontGetStringWidth(karma);
        fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_KILLS_FOLDER_SELECTED] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 159 - len / 2,
            karma,
            _editorFrmImages[46].getWidth(),
            _editorFrmImages[46].getWidth(),
            _colorTable[14723]);

        len = fontGetStringWidth(kills);
        fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_KILLS_FOLDER_SELECTED] + 5 * _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth() + 257 - len / 2,
            kills,
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _colorTable[18979]);

        characterEditorDrawFolders();

        fontSetCurrent(103);

        characterEditorDrawPcStats();
        characterEditorFolderViewInit();
    }

    fontSetCurrent(103);

    characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
    characterEditorDrawDerivedStats();

    if (!gCharacterEditorIsCreationMode) {
        gCharacterEditorSliderPlusBtn = buttonCreate(
            gCharacterEditorWindow,
            614,
            20,
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getHeight(),
            -1,
            522,
            521,
            522,
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_OFF].getData(),
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getData(),
            nullptr,
            96);
        gCharacterEditorSliderMinusBtn = buttonCreate(
            gCharacterEditorWindow,
            614,
            20 + _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getHeight() - 1,
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_OFF].getHeight(),
            -1,
            524,
            523,
            524,
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_OFF].getData(),
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getData(),
            nullptr,
            96);
        buttonSetCallbacks(gCharacterEditorSliderPlusBtn, _gsound_red_butt_press, nullptr);
        buttonSetCallbacks(gCharacterEditorSliderMinusBtn, _gsound_red_butt_press, nullptr);
    }

    characterEditorDrawSkills(0);
    characterEditorDrawCard();
    soundContinueAll();
    characterEditorDrawName();
    characterEditorDrawAge();
    characterEditorDrawGender();

    if (gCharacterEditorIsCreationMode) {
        x = NAME_BUTTON_X;
        btn = buttonCreate(
            gCharacterEditorWindow,
            x,
            NAME_BUTTON_Y,
            _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getHeight(),
            -1,
            -1,
            -1,
            NAME_BTN_CODE,
            gCharacterEditorFrmCopy[EDITOR_GRAPHIC_NAME_OFF],
            gCharacterEditorFrmCopy[EDITOR_GRAPHIC_NAME_ON],
            nullptr,
            32);
        if (btn != -1) {
            buttonSetMask(btn, _editorFrmImages[EDITOR_GRAPHIC_NAME_MASK].getData());
            buttonSetCallbacks(btn, _gsound_lrg_butt_press, nullptr);
        }

        x += _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getWidth();
        btn = buttonCreate(
            gCharacterEditorWindow,
            x,
            NAME_BUTTON_Y,
            _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getHeight(),
            -1,
            -1,
            -1,
            AGE_BTN_CODE,
            gCharacterEditorFrmCopy[EDITOR_GRAPHIC_AGE_OFF],
            gCharacterEditorFrmCopy[EDITOR_GRAPHIC_AGE_ON],
            nullptr,
            32);
        if (btn != -1) {
            buttonSetMask(btn, _editorFrmImages[EDITOR_GRAPHIC_AGE_MASK].getData());
            buttonSetCallbacks(btn, _gsound_lrg_butt_press, nullptr);
        }

        x += _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getWidth();
        btn = buttonCreate(
            gCharacterEditorWindow,
            x,
            NAME_BUTTON_Y,
            _editorFrmImages[EDITOR_GRAPHIC_SEX_ON].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_SEX_ON].getHeight(),
            -1,
            -1,
            -1,
            SEX_BTN_CODE,
            gCharacterEditorFrmCopy[EDITOR_GRAPHIC_SEX_OFF],
            gCharacterEditorFrmCopy[EDITOR_GRAPHIC_SEX_ON],
            nullptr,
            32);
        if (btn != -1) {
            buttonSetMask(btn, _editorFrmImages[EDITOR_GRAPHIC_SEX_MASK].getData());
            buttonSetCallbacks(btn, _gsound_lrg_butt_press, nullptr);
        }

        y = TAG_SKILLS_BUTTON_Y;
        for (i = 0; i < SKILL_COUNT; i++) {
            gCharacterEditorTagSkillBtns[i] = buttonCreate(
                gCharacterEditorWindow,
                TAG_SKILLS_BUTTON_X,
                y,
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getWidth(),
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getHeight(),
                -1,
                -1,
                -1,
                TAG_SKILLS_BUTTON_CODE + i,
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_OFF].getData(),
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getData(),
                nullptr,
                32);
            y += _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getHeight();
        }

        y = OPTIONAL_TRAITS_BTN_Y;
        for (i = 0; i < TRAIT_COUNT / 2; i++) {
            gCharacterEditorOptionalTraitBtns[i] = buttonCreate(
                gCharacterEditorWindow,
                OPTIONAL_TRAITS_LEFT_BTN_X,
                y,
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getWidth(),
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getHeight(),
                -1,
                -1,
                -1,
                OPTIONAL_TRAITS_BTN_CODE + i,
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_OFF].getData(),
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getData(),
                nullptr,
                32);
            y += _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getHeight() + OPTIONAL_TRAITS_BTN_SPACE;
        }

        y = OPTIONAL_TRAITS_BTN_Y;
        for (i = TRAIT_COUNT / 2; i < TRAIT_COUNT; i++) {
            gCharacterEditorOptionalTraitBtns[i] = buttonCreate(
                gCharacterEditorWindow,
                OPTIONAL_TRAITS_RIGHT_BTN_X,
                y,
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getWidth(),
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getHeight(),
                -1,
                -1,
                -1,
                OPTIONAL_TRAITS_BTN_CODE + i,
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_OFF].getData(),
                _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getData(),
                nullptr,
                32);
            y += _editorFrmImages[EDITOR_GRAPHIC_TAG_SKILL_BUTTON_ON].getHeight() + OPTIONAL_TRAITS_BTN_SPACE;
        }

        characterEditorDrawOptionalTraits();
    } else {
        x = NAME_BUTTON_X;
        blitBufferToBufferTrans(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_NAME_OFF],
            _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getHeight(),
            _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getWidth(),
            gCharacterEditorWindowBuffer + (EDITOR_WINDOW_WIDTH * NAME_BUTTON_Y) + x,
            EDITOR_WINDOW_WIDTH);

        x += _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getWidth();
        blitBufferToBufferTrans(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_AGE_OFF],
            _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getHeight(),
            _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getWidth(),
            gCharacterEditorWindowBuffer + (EDITOR_WINDOW_WIDTH * NAME_BUTTON_Y) + x,
            EDITOR_WINDOW_WIDTH);

        x += _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getWidth();
        blitBufferToBufferTrans(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_SEX_OFF],
            _editorFrmImages[EDITOR_GRAPHIC_SEX_ON].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_SEX_ON].getHeight(),
            _editorFrmImages[EDITOR_GRAPHIC_SEX_ON].getWidth(),
            gCharacterEditorWindowBuffer + (EDITOR_WINDOW_WIDTH * NAME_BUTTON_Y) + x,
            EDITOR_WINDOW_WIDTH);

        btn = buttonCreate(gCharacterEditorWindow,
            11,
            327,
            _editorFrmImages[EDITOR_GRAPHIC_FOLDER_MASK].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_FOLDER_MASK].getHeight(),
            -1,
            -1,
            -1,
            535,
            nullptr,
            nullptr,
            nullptr,
            BUTTON_FLAG_TRANSPARENT);
        if (btn != -1) {
            buttonSetMask(btn, _editorFrmImages[EDITOR_GRAPHIC_FOLDER_MASK].getData());
        }
    }

    if (gCharacterEditorIsCreationMode) {
        // +/- buttons for stats
        for (i = 0; i < 7; i++) {
            gCharacterEditorPrimaryStatPlusBtns[i] = buttonCreate(gCharacterEditorWindow,
                SPECIAL_STATS_BTN_X,
                gCharacterEditorPrimaryStatY[i],
                _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getWidth(),
                _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getHeight(),
                -1,
                518,
                503 + i,
                518,
                _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_OFF].getData(),
                _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getData(),
                nullptr,
                32);
            if (gCharacterEditorPrimaryStatPlusBtns[i] != -1) {
                buttonSetCallbacks(gCharacterEditorPrimaryStatPlusBtns[i], _gsound_red_butt_press, nullptr);
            }

            gCharacterEditorPrimaryStatMinusBtns[i] = buttonCreate(gCharacterEditorWindow,
                SPECIAL_STATS_BTN_X,
                gCharacterEditorPrimaryStatY[i] + _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getHeight() - 1,
                _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getWidth(),
                _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getHeight(),
                -1,
                518,
                510 + i,
                518,
                _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_OFF].getData(),
                _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getData(),
                nullptr,
                32);
            if (gCharacterEditorPrimaryStatMinusBtns[i] != -1) {
                buttonSetCallbacks(gCharacterEditorPrimaryStatMinusBtns[i], _gsound_red_butt_press, nullptr);
            }
        }
    }

    characterEditorRegisterInfoAreas();
    soundContinueAll();

    fontSetCurrent(103);
    editorBuildFooterButton(0, 320, 501, gCharacterEditorIsCreationMode ? 101 : 103);
    editorBuildFooterButton(1, 423, 500, 100);
    editorBuildFooterButton(2, 526, 502, 102);

    windowRefresh(gCharacterEditorWindow);
    indicatorBarHide();

    return 0;
}

// 0x433AA8
static void characterEditorWindowFree()
{
    if (gCharacterEditorFolderViewScrollDownBtn != -1) {
        buttonDestroy(gCharacterEditorFolderViewScrollDownBtn);
        gCharacterEditorFolderViewScrollDownBtn = -1;
    }

    if (gCharacterEditorFolderViewScrollUpBtn != -1) {
        buttonDestroy(gCharacterEditorFolderViewScrollUpBtn);
        gCharacterEditorFolderViewScrollUpBtn = -1;
    }

    windowDestroy(gCharacterEditorWindow);

    for (int index = 0; index < EDITOR_GRAPHIC_COUNT; index++) {
        _editorFrmImages[index].unlock();

        if (gCharacterEditorFrmShouldCopy[index]) {
            internal_free(gCharacterEditorFrmCopy[index]);
        }
    }

    _editorBackgroundFrmImage.unlock();

    // NOTE: Uninline.
    genericReputationFree();

    // NOTE: Uninline.
    karmaFree();

    // SFALL: Custom karma folder.
    customKarmaFolderFree();

    // SFALL: Custom town reputation.
    customTownReputationFree();

    messageListFree(&gCharacterEditorMessageList);

    interfaceBarRefresh();

    if (gCharacterEditorIsoWasEnabled) {
        isoEnable();
    }

    colorCycleEnable();
    gameMouseSetCursor(MOUSE_CURSOR_ARROW);

    fontSetCurrent(gCharacterEditorOldFont);

    if (gCharacterEditorIsCreationMode) {
        skillsSetTagged(gCharacterEditorTempTaggedSkills, 3);
        traitsSetSelected(gCharacterEditorTempTraits[0], gCharacterEditorTempTraits[1]);
        characterEditorSelectedItem = 0;
        critterAdjustHitPoints(gDude, 1000);
    }

    indicatorBarShow();
}

// CharEditInit
// 0x433C0C
void characterEditorInit()
{
    int i;

    characterEditorSelectedItem = 0;
    gCharacterEditorCurrentSkill = 0;
    gCharacterEditorSkillValueAdjustmentSliderY = 27;
    gCharacterEditorHasFreePerk = 0;
    characterEditorWindowSelectedFolder = EDITOR_FOLDER_PERKS;

    for (i = 0; i < 2; i++) {
        gCharacterEditorTempTraits[i] = -1;
        gCharacterEditorOptionalTraitsBackup[i] = -1;
    }

    gCharacterEditorRemainingCharacterPoints = 5;
    gCharacterEditorLastLevel = 1;
}

// handle name input
static int _get_input_str(int win, int cancelKeyCode, char* text, int maxLength, int x, int y, int textColor, int backgroundColor, int flags)
{
    int cursorWidth = fontGetStringWidth("_") - 4;
    int windowWidth = windowGetWidth(win);
    int v60 = fontGetLineHeight();
    unsigned char* windowBuffer = windowGetBuffer(win);
    if (maxLength > 255) {
        maxLength = 255;
    }

    char copy[257];
    strcpy(copy, text);

    size_t nameLength = strlen(text);
    copy[nameLength] = ' ';
    copy[nameLength + 1] = '\0';

    int nameWidth = fontGetStringWidth(copy);

    bufferFill(windowBuffer + windowWidth * y + x, nameWidth, fontGetLineHeight(), windowWidth, backgroundColor);
    fontDrawText(windowBuffer + windowWidth * y + x, copy, windowWidth, windowWidth, textColor);

    windowRefresh(win);

    beginTextInput();

    int blinkingCounter = 3;
    bool blink = false;

    int rc = 1;
    while (rc == 1) {
        sharedFpsLimiter.mark();

        _frame_time = getTicks();

        int keyCode = inputGetInput();
        if (keyCode == cancelKeyCode) {
            rc = 0;
        } else if (keyCode == KEY_RETURN) {
            soundPlayFile("ib1p1xx1");
            rc = 0;
        } else if (keyCode == KEY_ESCAPE || _game_user_wants_to_quit != 0) {
            rc = -1;
        } else {
            if ((keyCode == KEY_DELETE || keyCode == KEY_BACKSPACE) && nameLength >= 1) {
                bufferFill(windowBuffer + windowWidth * y + x, fontGetStringWidth(copy), v60, windowWidth, backgroundColor);
                copy[nameLength - 1] = ' ';
                copy[nameLength] = '\0';
                fontDrawText(windowBuffer + windowWidth * y + x, copy, windowWidth, windowWidth, textColor);
                nameLength--;

                windowRefresh(win);
            } else if ((keyCode >= KEY_FIRST_INPUT_CHARACTER && keyCode <= KEY_LAST_INPUT_CHARACTER) && nameLength < maxLength) {
                if ((flags & 0x01) != 0) {
                    if (!_isdoschar(keyCode)) {
                        break;
                    }
                }

                bufferFill(windowBuffer + windowWidth * y + x, fontGetStringWidth(copy), v60, windowWidth, backgroundColor);

                copy[nameLength] = keyCode & 0xFF;
                copy[nameLength + 1] = ' ';
                copy[nameLength + 2] = '\0';
                fontDrawText(windowBuffer + windowWidth * y + x, copy, windowWidth, windowWidth, textColor);
                nameLength++;

                windowRefresh(win);
            }
        }

        blinkingCounter -= 1;
        if (blinkingCounter == 0) {
            blinkingCounter = 3;

            int color = blink ? backgroundColor : textColor;
            blink = !blink;

            bufferFill(windowBuffer + windowWidth * y + x + fontGetStringWidth(copy) - cursorWidth, cursorWidth, v60 - 2, windowWidth, color);
        }

        windowRefresh(win);

        delay_ms(1000 / 24 - (getTicks() - _frame_time));

        renderPresent();
        sharedFpsLimiter.throttle();
    }

    endTextInput();

    if (rc == 0 || nameLength > 0) {
        copy[nameLength] = '\0';
        strcpy(text, copy);
    }

    return rc;
}

// 0x434060
bool _isdoschar(int ch)
{
    const char* punctuations = "#@!$`'~^&()-_=[]{}";

    if (isalnum(ch)) {
        return true;
    }

    size_t length = strlen(punctuations);
    for (size_t index = 0; index < length; index++) {
        if (punctuations[index] == ch) {
            return true;
        }
    }

    return false;
}

// copy filename replacing extension
//
// 0x4340D0
char* _strmfe(char* dest, const char* name, const char* ext)
{
    char* save = dest;

    while (*name != '\0' && *name != '.') {
        *dest++ = *name++;
    }

    *dest++ = '.';

    strcpy(dest, ext);

    return save;
}

// 0x43410C
static void characterEditorDrawFolders()
{
    if (gCharacterEditorIsCreationMode) {
        return;
    }

    blitBufferToBuffer(_editorBackgroundFrmImage.getData() + (360 * 640) + 34, 280, 120, 640, gCharacterEditorWindowBuffer + (360 * 640) + 34, 640);

    fontSetCurrent(101);

    switch (characterEditorWindowSelectedFolder) {
    case EDITOR_FOLDER_PERKS:
        blitBufferToBuffer(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED],
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getHeight(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            gCharacterEditorWindowBuffer + (327 * 640) + 11,
            640);
        characterEditorDrawPerksFolder();
        break;
    case EDITOR_FOLDER_KARMA:
        blitBufferToBuffer(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_KARMA_FOLDER_SELECTED],
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getHeight(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            gCharacterEditorWindowBuffer + (327 * 640) + 11,
            640);
        characterEditorDrawKarmaFolder();
        break;
    case EDITOR_FOLDER_KILLS:
        blitBufferToBuffer(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_KILLS_FOLDER_SELECTED],
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getHeight(),
            _editorFrmImages[EDITOR_GRAPHIC_PERKS_FOLDER_SELECTED].getWidth(),
            gCharacterEditorWindowBuffer + (327 * 640) + 11,
            640);
        gCharacterEditorKillsCount = characterEditorDrawKillsFolder();
        break;
    default:
        debugPrint("\n ** Unknown folder type! **\n");
        break;
    }
}

// 0x434238
static void characterEditorDrawPerksFolder()
{
    const char* string;
    char perkName[80];
    int perk;
    int perkLevel;
    bool hasContent = false;

    characterEditorFolderViewClear();

    if (gCharacterEditorTempTraits[0] != -1) {
        // TRAITS
        string = editorMessage(156);
        if (characterEditorFolderViewDrawHeading(string)) {
            gCharacterEditorFolderCardFrmId = 54;
            // Optional Traits
            gCharacterEditorFolderCardTitle = editorMessage(146);
            gCharacterEditorFolderCardSubtitle = nullptr;
            // Optional traits describe your character in more detail. All traits will have positive and negative effects. You may choose up to two traits during creation.
            gCharacterEditorFolderCardDescription = editorMessage(147);
            hasContent = true;
        }

        if (gCharacterEditorTempTraits[0] != -1) {
            string = traitGetName(gCharacterEditorTempTraits[0]);
            if (characterEditorFolderViewDrawString(string)) {
                gCharacterEditorFolderCardFrmId = traitGetFrmId(gCharacterEditorTempTraits[0]);
                gCharacterEditorFolderCardTitle = traitGetName(gCharacterEditorTempTraits[0]);
                gCharacterEditorFolderCardSubtitle = nullptr;
                gCharacterEditorFolderCardDescription = traitGetDescription(gCharacterEditorTempTraits[0]);
                hasContent = true;
            }
        }

        if (gCharacterEditorTempTraits[1] != -1) {
            string = traitGetName(gCharacterEditorTempTraits[1]);
            if (characterEditorFolderViewDrawString(string)) {
                gCharacterEditorFolderCardFrmId = traitGetFrmId(gCharacterEditorTempTraits[1]);
                gCharacterEditorFolderCardTitle = traitGetName(gCharacterEditorTempTraits[1]);
                gCharacterEditorFolderCardSubtitle = nullptr;
                gCharacterEditorFolderCardDescription = traitGetDescription(gCharacterEditorTempTraits[1]);
                hasContent = true;
            }
        }
    }

    for (perk = 0; perk < PERK_COUNT; perk++) {
        if (perkGetRank(gDude, perk) != 0) {
            break;
        }
    }

    if (perk != PERK_COUNT) {
        // PERKS
        string = editorMessage(109);
        characterEditorFolderViewDrawHeading(string);

        for (perk = 0; perk < PERK_COUNT; perk++) {
            perkLevel = perkGetRank(gDude, perk);
            if (perkLevel != 0) {
                string = perkGetName(perk);

                if (perkLevel == 1) {
                    snprintf(perkName, sizeof(perkName), "%s", string);
                } else {
                    snprintf(perkName, sizeof(perkName), "%s (%d)", string, perkLevel);
                }

                if (characterEditorFolderViewDrawString(perkName)) {
                    gCharacterEditorFolderCardFrmId = perkGetFrmId(perk);
                    gCharacterEditorFolderCardTitle = perkGetName(perk);
                    gCharacterEditorFolderCardSubtitle = nullptr;
                    gCharacterEditorFolderCardDescription = perkGetDescription(perk);
                    hasContent = true;
                }
            }
        }
    }

    if (!hasContent) {
        gCharacterEditorFolderCardFrmId = 71;
        // Perks
        gCharacterEditorFolderCardTitle = editorMessage(124);
        gCharacterEditorFolderCardSubtitle = nullptr;
        // Perks add additional abilities. Every third experience level, you can choose one perk.
        gCharacterEditorFolderCardDescription = editorMessage(127);
    }
}

// 0x434498
static int characterEditorKillsCompare(const void* a1, const void* a2)
{
    const KillInfo* v1 = (const KillInfo*)a1;
    const KillInfo* v2 = (const KillInfo*)a2;
    return compat_stricmp(v1->name, v2->name);
}

// 0x4344A4
static int characterEditorDrawKillsFolder()
{
    int i;
    int killsCount;
    KillInfo kills[19];
    int usedKills = 0;
    bool hasContent = false;

    characterEditorFolderViewClear();

    for (i = 0; i < KILL_TYPE_COUNT; i++) {
        killsCount = killsGetByType(i);
        if (killsCount != 0) {
            KillInfo* killInfo = &(kills[usedKills]);
            killInfo->name = killTypeGetName(i);
            killInfo->killTypeId = i;
            killInfo->kills = killsCount;
            usedKills++;
        }
    }

    if (usedKills != 0) {
        qsort(kills, usedKills, sizeof(*kills), characterEditorKillsCompare);

        for (i = 0; i < usedKills; i++) {
            KillInfo* killInfo = &(kills[i]);
            if (characterEditorFolderViewDrawKillsEntry(killInfo->name, killInfo->kills)) {
                gCharacterEditorFolderCardFrmId = 46;
                gCharacterEditorFolderCardTitle = gCharacterEditorFolderCardString;
                gCharacterEditorFolderCardSubtitle = nullptr;
                gCharacterEditorFolderCardDescription = killTypeGetDescription(kills[i].killTypeId);
                snprintf(gCharacterEditorFolderCardString, sizeof(gCharacterEditorFolderCardString), "%s %s", killInfo->name, editorMessage(126));
                hasContent = true;
            }
        }
    }

    if (!hasContent) {
        gCharacterEditorFolderCardFrmId = 46;
        gCharacterEditorFolderCardTitle = editorMessage(126);
        gCharacterEditorFolderCardSubtitle = nullptr;
        gCharacterEditorFolderCardDescription = editorMessage(129);
    }

    return usedKills;
}

// 0x4345DC
static void characterEditorDrawBigNumber(int x, int y, int flags, int value, int previousValue, int windowHandle)
{
    Rect rect;
    int windowWidth;
    unsigned char* windowBuf;
    int tens;
    int ones;
    unsigned char* tensBufferPtr;
    unsigned char* onesBufferPtr;
    unsigned char* numbersGraphicBufferPtr;

    windowWidth = windowGetWidth(windowHandle);
    windowBuf = windowGetBuffer(windowHandle);

    rect.left = x;
    rect.top = y;
    rect.right = x + BIG_NUM_WIDTH * 2;
    rect.bottom = y + BIG_NUM_HEIGHT;

    numbersGraphicBufferPtr = _editorFrmImages[0].getData();

    if (flags & RED_NUMBERS) {
        // First half of the bignum.frm is white,
        // second half is red.
        numbersGraphicBufferPtr += _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth() / 2;
    }

    tensBufferPtr = windowBuf + windowWidth * y + x;
    onesBufferPtr = tensBufferPtr + BIG_NUM_WIDTH;

    if (value >= 0 && value <= 99 && previousValue >= 0 && previousValue <= 99) {
        tens = value / 10;
        ones = value % 10;

        if (flags & ANIMATE) {
            if (previousValue % 10 != ones) {
                _frame_time = getTicks();
                blitBufferToBuffer(numbersGraphicBufferPtr + BIG_NUM_WIDTH * 11,
                    BIG_NUM_WIDTH,
                    BIG_NUM_HEIGHT,
                    _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth(),
                    onesBufferPtr,
                    windowWidth);
                windowRefreshRect(windowHandle, &rect);
                renderPresent();
                delay_ms(BIG_NUM_ANIMATION_DELAY - (getTicks() - _frame_time));
            }

            blitBufferToBuffer(numbersGraphicBufferPtr + BIG_NUM_WIDTH * ones,
                BIG_NUM_WIDTH,
                BIG_NUM_HEIGHT,
                _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth(),
                onesBufferPtr,
                windowWidth);
            windowRefreshRect(windowHandle, &rect);
            renderPresent();

            if (previousValue / 10 != tens) {
                _frame_time = getTicks();
                blitBufferToBuffer(numbersGraphicBufferPtr + BIG_NUM_WIDTH * 11,
                    BIG_NUM_WIDTH,
                    BIG_NUM_HEIGHT,
                    _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth(),
                    tensBufferPtr,
                    windowWidth);
                windowRefreshRect(windowHandle, &rect);
                renderPresent();
                delay_ms(BIG_NUM_ANIMATION_DELAY - (getTicks() - _frame_time));
            }

            blitBufferToBuffer(numbersGraphicBufferPtr + BIG_NUM_WIDTH * tens,
                BIG_NUM_WIDTH,
                BIG_NUM_HEIGHT,
                _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth(),
                tensBufferPtr,
                windowWidth);
            windowRefreshRect(windowHandle, &rect);
            renderPresent();
        } else {
            blitBufferToBuffer(numbersGraphicBufferPtr + BIG_NUM_WIDTH * tens,
                BIG_NUM_WIDTH,
                BIG_NUM_HEIGHT,
                _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth(),
                tensBufferPtr,
                windowWidth);
            blitBufferToBuffer(numbersGraphicBufferPtr + BIG_NUM_WIDTH * ones,
                BIG_NUM_WIDTH,
                BIG_NUM_HEIGHT,
                _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth(),
                onesBufferPtr,
                windowWidth);
        }
    } else {

        blitBufferToBuffer(numbersGraphicBufferPtr + BIG_NUM_WIDTH * 9,
            BIG_NUM_WIDTH,
            BIG_NUM_HEIGHT,
            _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth(),
            tensBufferPtr,
            windowWidth);
        blitBufferToBuffer(numbersGraphicBufferPtr + BIG_NUM_WIDTH * 9,
            BIG_NUM_WIDTH,
            BIG_NUM_HEIGHT,
            _editorFrmImages[EDITOR_GRAPHIC_BIG_NUMBERS].getWidth(),
            onesBufferPtr,
            windowWidth);
    }
}

// 0x434920
static void characterEditorDrawPcStats()
{
    int color;
    int y;
    char* formattedValue;
    // NOTE: The length of this buffer is 8 bytes, which is enough to display
    // 999,999 (7 bytes NULL-terminated) experience points. Usually a player
    // will never gain that much during normal gameplay.
    //
    // However it's possible to use one of the F2 modding tools and savegame
    // editors to receive rediculous amount of experience points. Vanilla is
    // able to handle it, because `stringBuffer` acts as continuation of
    // `formattedValueBuffer`. This is not the case with MSVC, where
    // insufficient space for xp greater then 999,999 ruins the stack. In order
    // to fix the `formattedValueBuffer` is expanded to 16 bytes, so it should
    // be possible to store max 32-bit integer (4,294,967,295).
    char formattedValueBuffer[16];
    char stringBuffer[128];

    if (gCharacterEditorIsCreationMode) {
        return;
    }

    fontSetCurrent(101);

    blitBufferToBuffer(_editorBackgroundFrmImage.getData() + 640 * 280 + 32, 124, 32, 640, gCharacterEditorWindowBuffer + 640 * 280 + 32, 640);

    // LEVEL
    y = 280;
    if (characterEditorSelectedItem != 7) {
        color = _colorTable[992];
    } else {
        color = _colorTable[32747];
    }

    int level = pcGetStat(PC_STAT_LEVEL);
    snprintf(stringBuffer, sizeof(stringBuffer), "%s %d",
        editorMessage(113),
        level);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 32, stringBuffer, 640, 640, color);

    // EXPERIENCE
    y += fontGetLineHeight() + 1;
    if (characterEditorSelectedItem != 8) {
        color = _colorTable[992];
    } else {
        color = _colorTable[32747];
    }

    int exp = pcGetStat(PC_STAT_EXPERIENCE);
    snprintf(stringBuffer, sizeof(stringBuffer), "%s %s",
        editorMessage(114),
        _itostndn(exp, formattedValueBuffer));
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 32, stringBuffer, 640, 640, color);

    // EXP NEEDED TO NEXT LEVEL
    y += fontGetLineHeight() + 1;
    if (characterEditorSelectedItem != 9) {
        color = _colorTable[992];
    } else {
        color = _colorTable[32747];
    }

    int expToNextLevel = pcGetExperienceForNextLevel();
    int expMsgId;
    if (expToNextLevel == -1) {
        expMsgId = 115;
        formattedValue = byte_5016E4;
    } else {
        expMsgId = 115;
        if (expToNextLevel > 999999) {
            expMsgId = 175;
        }
        formattedValue = _itostndn(expToNextLevel, formattedValueBuffer);
    }

    snprintf(stringBuffer, sizeof(stringBuffer), "%s %s",
        editorMessage(expMsgId),
        formattedValue);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 32, stringBuffer, 640, 640, color);
}

// 0x434B38
static void characterEditorDrawPrimaryStat(int stat, bool animate, int previousValue)
{
    int off;
    int color;
    const char* description;
    int value;
    int flags;
    int messageListItemId;

    fontSetCurrent(101);

    if (stat == RENDER_ALL_STATS) {
        // NOTE: Original code is different, looks like tail recursion
        // optimization.
        for (stat = 0; stat < 7; stat++) {
            characterEditorDrawPrimaryStat(stat, 0, 0);
        }
        return;
    }

    if (characterEditorSelectedItem == stat) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    off = 640 * (gCharacterEditorPrimaryStatY[stat] + 8) + 103;

    // TODO: The original code is different.
    if (gCharacterEditorIsCreationMode) {
        value = critterGetBaseStatWithTraitModifier(gDude, stat) + critterGetBonusStat(gDude, stat);

        flags = 0;

        if (animate) {
            flags |= ANIMATE;
        }

        if (value > 10) {
            flags |= RED_NUMBERS;
        }

        characterEditorDrawBigNumber(58, gCharacterEditorPrimaryStatY[stat], flags, value, previousValue, gCharacterEditorWindow);

        blitBufferToBuffer(_editorBackgroundFrmImage.getData() + off, 40, fontGetLineHeight(), 640, gCharacterEditorWindowBuffer + off, 640);

        messageListItemId = critterGetStat(gDude, stat) + 199;
        if (messageListItemId > 210) {
            messageListItemId = 210;
        }

        description = editorMessage(messageListItemId);
        fontDrawText(gCharacterEditorWindowBuffer + 640 * (gCharacterEditorPrimaryStatY[stat] + 8) + 103, description, 640, 640, color);
    } else {
        value = critterGetStat(gDude, stat);
        characterEditorDrawBigNumber(58, gCharacterEditorPrimaryStatY[stat], 0, value, 0, gCharacterEditorWindow);
        blitBufferToBuffer(_editorBackgroundFrmImage.getData() + off, 40, fontGetLineHeight(), 640, gCharacterEditorWindowBuffer + off, 640);

        value = critterGetStat(gDude, stat);
        if (value > 10) {
            value = 10;
        }

        description = statGetValueDescription(value);
        fontDrawText(gCharacterEditorWindowBuffer + off, description, 640, 640, color);
    }
}

// 0x434F18
static void characterEditorDrawGender()
{
    int gender;
    char* str;
    char text[32];
    int x, width;

    fontSetCurrent(103);

    gender = critterGetStat(gDude, STAT_GENDER);
    str = editorMessage(107 + gender);

    strcpy(text, str);

    width = _editorFrmImages[EDITOR_GRAPHIC_SEX_ON].getWidth();
    x = (width / 2) - (fontGetStringWidth(text) / 2);

    memcpy(gCharacterEditorFrmCopy[11],
        _editorFrmImages[EDITOR_GRAPHIC_SEX_ON].getData(),
        width * _editorFrmImages[EDITOR_GRAPHIC_SEX_ON].getHeight());
    memcpy(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_SEX_OFF],
        _editorFrmImages[10].getData(),
        width * _editorFrmImages[EDITOR_GRAPHIC_SEX_OFF].getHeight());

    x += 6 * width;
    fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_SEX_ON] + x, text, width, width, _colorTable[14723]);
    fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_SEX_OFF] + x, text, width, width, _colorTable[18979]);
}

// 0x43501C
static void characterEditorDrawAge()
{
    int age;
    char* str;
    char text[32];
    int x, width;

    fontSetCurrent(103);

    age = critterGetStat(gDude, STAT_AGE);
    str = editorMessage(104);

    snprintf(text, sizeof(text), "%s %d", str, age);

    width = _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getWidth();
    x = (width / 2) + 1 - (fontGetStringWidth(text) / 2);

    memcpy(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_AGE_ON],
        _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getData(),
        width * _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getHeight());
    memcpy(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_AGE_OFF],
        _editorFrmImages[EDITOR_GRAPHIC_AGE_OFF].getData(),
        width * _editorFrmImages[EDITOR_GRAPHIC_AGE_ON].getHeight());

    x += 6 * width;
    fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_AGE_ON] + x, text, width, width, _colorTable[14723]);
    fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_AGE_OFF] + x, text, width, width, _colorTable[18979]);
}

// 0x435118
static void characterEditorDrawName()
{
    char* str;
    char text[32];
    int x, width;
    char *pch, tmp;
    bool has_space;

    fontSetCurrent(103);

    str = critterGetName(gDude);
    strcpy(text, str);

    if (fontGetStringWidth(text) > 100) {
        pch = text;
        has_space = false;
        while (*pch != '\0') {
            tmp = *pch;
            *pch = '\0';
            if (tmp == ' ') {
                has_space = true;
            }

            if (fontGetStringWidth(text) > 100) {
                break;
            }

            *pch = tmp;
            pch++;
        }

        if (has_space) {
            pch = text + strlen(text);
            while (pch != text && *pch != ' ') {
                *pch = '\0';
                pch--;
            }
        }
    }

    width = _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getWidth();
    x = (width / 2) + 3 - (fontGetStringWidth(text) / 2);

    memcpy(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_NAME_ON],
        _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getData(),
        _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getWidth() * _editorFrmImages[EDITOR_GRAPHIC_NAME_ON].getHeight());
    memcpy(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_NAME_OFF],
        _editorFrmImages[EDITOR_GRAPHIC_NAME_OFF].getData(),
        _editorFrmImages[EDITOR_GRAPHIC_NAME_OFF].getWidth() * _editorFrmImages[EDITOR_GRAPHIC_NAME_OFF].getHeight());

    x += 6 * width;
    fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_NAME_ON] + x, text, width, width, _colorTable[14723]);
    fontDrawText(gCharacterEditorFrmCopy[EDITOR_GRAPHIC_NAME_OFF] + x, text, width, width, _colorTable[18979]);
}

// 0x43527C
static void characterEditorDrawDerivedStats()
{
    int conditions;
    int color;
    const char* messageListItemText;
    char t[420]; // TODO: Size is wrong.
    int y;

    conditions = gDude->data.critter.combat.results;

    fontSetCurrent(101);

    y = 46;

    blitBufferToBuffer(_editorBackgroundFrmImage.getData() + 640 * y + 194, 118, 108, 640, gCharacterEditorWindowBuffer + 640 * y + 194, 640);

    // Hit Points
    if (characterEditorSelectedItem == EDITOR_HIT_POINTS) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    int currHp;
    int maxHp;
    if (gCharacterEditorIsCreationMode) {
        maxHp = critterGetStat(gDude, STAT_MAXIMUM_HIT_POINTS);
        currHp = maxHp;
    } else {
        maxHp = critterGetStat(gDude, STAT_MAXIMUM_HIT_POINTS);
        currHp = critterGetHitPoints(gDude);
    }

    messageListItemText = editorMessage(300);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    snprintf(t, sizeof(t), "%d/%d", currHp, maxHp);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 263, t, 640, 640, color);

    // Poisoned
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_POISONED) {
        color = critterGetPoison(gDude) != 0 ? _colorTable[32747] : _colorTable[15845];
    } else {
        color = critterGetPoison(gDude) != 0 ? _colorTable[992] : _colorTable[1313];
    }

    messageListItemText = editorMessage(312);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    // Radiated
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_RADIATED) {
        color = critterGetRadiation(gDude) != 0 ? _colorTable[32747] : _colorTable[15845];
    } else {
        color = critterGetRadiation(gDude) != 0 ? _colorTable[992] : _colorTable[1313];
    }

    messageListItemText = editorMessage(313);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    // Eye Damage
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_EYE_DAMAGE) {
        color = (conditions & DAM_BLIND) ? _colorTable[32747] : _colorTable[15845];
    } else {
        color = (conditions & DAM_BLIND) ? _colorTable[992] : _colorTable[1313];
    }

    messageListItemText = editorMessage(314);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    // Crippled Right Arm
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_CRIPPLED_RIGHT_ARM) {
        color = (conditions & DAM_CRIP_ARM_RIGHT) ? _colorTable[32747] : _colorTable[15845];
    } else {
        color = (conditions & DAM_CRIP_ARM_RIGHT) ? _colorTable[992] : _colorTable[1313];
    }

    messageListItemText = editorMessage(315);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    // Crippled Left Arm
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_CRIPPLED_LEFT_ARM) {
        color = (conditions & DAM_CRIP_ARM_LEFT) ? _colorTable[32747] : _colorTable[15845];
    } else {
        color = (conditions & DAM_CRIP_ARM_LEFT) ? _colorTable[992] : _colorTable[1313];
    }

    messageListItemText = editorMessage(316);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    // Crippled Right Leg
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_CRIPPLED_RIGHT_LEG) {
        color = (conditions & DAM_CRIP_LEG_RIGHT) ? _colorTable[32747] : _colorTable[15845];
    } else {
        color = (conditions & DAM_CRIP_LEG_RIGHT) ? _colorTable[992] : _colorTable[1313];
    }

    messageListItemText = editorMessage(317);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    // Crippled Left Leg
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_CRIPPLED_LEFT_LEG) {
        color = (conditions & DAM_CRIP_LEG_LEFT) ? _colorTable[32747] : _colorTable[15845];
    } else {
        color = (conditions & DAM_CRIP_LEG_LEFT) ? _colorTable[992] : _colorTable[1313];
    }

    messageListItemText = editorMessage(318);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    y = 179;

    blitBufferToBuffer(_editorBackgroundFrmImage.getData() + 640 * y + 194, 116, 130, 640, gCharacterEditorWindowBuffer + 640 * y + 194, 640);

    // Armor Class
    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_ARMOR_CLASS) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(302);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    compat_itoa(critterGetStat(gDude, STAT_ARMOR_CLASS), t, 10);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);

    // Action Points
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_ACTION_POINTS) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(301);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    compat_itoa(critterGetStat(gDude, STAT_MAXIMUM_ACTION_POINTS), t, 10);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);

    // Carry Weight
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_CARRY_WEIGHT) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(311);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    compat_itoa(critterGetStat(gDude, STAT_CARRY_WEIGHT), t, 10);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, critterIsEncumbered(gDude) ? _colorTable[31744] : color);

    // Melee Damage
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_MELEE_DAMAGE) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(304);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    // SFALL: Display melee damage without "Bonus HtH Damage" bonus.
    int meleeDamage = critterGetStat(gDude, STAT_MELEE_DAMAGE);
    if (!damageModGetDisplayBonusDamage()) {
        meleeDamage -= 2 * perkGetRank(gDude, PERK_BONUS_HTH_DAMAGE);
    }

    compat_itoa(meleeDamage, t, 10);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);

    // Damage Resistance
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_DAMAGE_RESISTANCE) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(305);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    snprintf(t, sizeof(t), "%d%%", critterGetStat(gDude, STAT_DAMAGE_RESISTANCE));
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);

    // Poison Resistance
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_POISON_RESISTANCE) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(306);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    snprintf(t, sizeof(t), "%d%%", critterGetStat(gDude, STAT_POISON_RESISTANCE));
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);

    // Radiation Resistance
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_RADIATION_RESISTANCE) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(307);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    snprintf(t, sizeof(t), "%d%%", critterGetStat(gDude, STAT_RADIATION_RESISTANCE));
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);

    // Sequence
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_SEQUENCE) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(308);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    compat_itoa(critterGetStat(gDude, STAT_SEQUENCE), t, 10);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);

    // Healing Rate
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_HEALING_RATE) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(309);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    compat_itoa(critterGetStat(gDude, STAT_HEALING_RATE), t, 10);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);

    // Critical Chance
    y += fontGetLineHeight() + 3;

    if (characterEditorSelectedItem == EDITOR_FIRST_DERIVED_STAT + EDITOR_DERIVED_STAT_CRITICAL_CHANCE) {
        color = _colorTable[32747];
    } else {
        color = _colorTable[992];
    }

    messageListItemText = editorMessage(310);
    snprintf(t, sizeof(t), "%s", messageListItemText);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 194, t, 640, 640, color);

    snprintf(t, sizeof(t), "%d%%", critterGetStat(gDude, STAT_CRITICAL_CHANCE));
    fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 288, t, 640, 640, color);
}

// 0x436154
static void characterEditorDrawSkills(int a1)
{
    int selectedSkill = -1;
    const char* str;
    int i;
    int color;
    int y;
    int value;
    char valueString[32];

    if (characterEditorSelectedItem >= EDITOR_FIRST_SKILL && characterEditorSelectedItem < 79) {
        selectedSkill = characterEditorSelectedItem - EDITOR_FIRST_SKILL;
    }

    if (!gCharacterEditorIsCreationMode && a1 == 0) {
        buttonDestroy(gCharacterEditorSliderPlusBtn);
        buttonDestroy(gCharacterEditorSliderMinusBtn);
        gCharacterEditorSliderMinusBtn = -1;
        gCharacterEditorSliderPlusBtn = -1;
    }

    blitBufferToBuffer(_editorBackgroundFrmImage.getData() + 370, 270, 252, 640, gCharacterEditorWindowBuffer + 370, 640);

    fontSetCurrent(103);

    // SKILLS
    str = editorMessage(117);
    fontDrawText(gCharacterEditorWindowBuffer + 640 * 5 + 380, str, 640, 640, _colorTable[18979]);

    if (!gCharacterEditorIsCreationMode) {
        // SKILL POINTS
        str = editorMessage(112);
        fontDrawText(gCharacterEditorWindowBuffer + 640 * 233 + 400, str, 640, 640, _colorTable[18979]);

        value = pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS);
        characterEditorDrawBigNumber(522, 228, 0, value, 0, gCharacterEditorWindow);
    } else {
        // TAG SKILLS
        str = editorMessage(138);
        fontDrawText(gCharacterEditorWindowBuffer + 640 * 233 + 422, str, 640, 640, _colorTable[18979]);

        if (a1 == 2 && !gCharacterEditorIsSkillsFirstDraw) {
            characterEditorDrawBigNumber(522, 228, ANIMATE, gCharacterEditorTaggedSkillCount, gCharacterEditorOldTaggedSkillCount, gCharacterEditorWindow);
        } else {
            characterEditorDrawBigNumber(522, 228, 0, gCharacterEditorTaggedSkillCount, 0, gCharacterEditorWindow);
            gCharacterEditorIsSkillsFirstDraw = 0;
        }
    }

    skillsSetTagged(gCharacterEditorTempTaggedSkills, NUM_TAGGED_SKILLS);

    fontSetCurrent(101);

    y = 27;
    for (i = 0; i < SKILL_COUNT; i++) {
        if (i == selectedSkill) {
            if (i != gCharacterEditorTempTaggedSkills[0] && i != gCharacterEditorTempTaggedSkills[1] && i != gCharacterEditorTempTaggedSkills[2] && i != gCharacterEditorTempTaggedSkills[3]) {
                color = _colorTable[32747];
            } else {
                color = _colorTable[32767];
            }
        } else {
            if (i != gCharacterEditorTempTaggedSkills[0] && i != gCharacterEditorTempTaggedSkills[1] && i != gCharacterEditorTempTaggedSkills[2] && i != gCharacterEditorTempTaggedSkills[3]) {
                color = _colorTable[992];
            } else {
                color = _colorTable[21140];
            }
        }

        str = skillGetName(i);
        fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 380, str, 640, 640, color);

        value = skillGetValue(gDude, i);
        snprintf(valueString, sizeof(valueString), "%d%%", value);

        fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 573, valueString, 640, 640, color);

        y += fontGetLineHeight() + 1;
    }

    if (!gCharacterEditorIsCreationMode) {
        y = gCharacterEditorCurrentSkill * (fontGetLineHeight() + 1);
        gCharacterEditorSkillValueAdjustmentSliderY = y + 27;

        blitBufferToBufferTrans(
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER].getData(),
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER].getWidth(),
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER].getHeight(),
            _editorFrmImages[EDITOR_GRAPHIC_SLIDER].getWidth(),
            gCharacterEditorWindowBuffer + 640 * (y + 16) + 592,
            640);

        if (a1 == 0) {
            if (gCharacterEditorSliderPlusBtn == -1) {
                gCharacterEditorSliderPlusBtn = buttonCreate(
                    gCharacterEditorWindow,
                    614,
                    gCharacterEditorSkillValueAdjustmentSliderY - 7,
                    _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getWidth(),
                    _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getHeight(),
                    -1,
                    522,
                    521,
                    522,
                    _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_OFF].getData(),
                    _editorFrmImages[EDITOR_GRAPHIC_SLIDER_PLUS_ON].getData(),
                    nullptr,
                    96);
                buttonSetCallbacks(gCharacterEditorSliderPlusBtn, _gsound_red_butt_press, nullptr);
            }

            if (gCharacterEditorSliderMinusBtn == -1) {
                gCharacterEditorSliderMinusBtn = buttonCreate(
                    gCharacterEditorWindow,
                    614,
                    gCharacterEditorSkillValueAdjustmentSliderY + 4 - 12 + _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getHeight(),
                    _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getWidth(),
                    _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_OFF].getHeight(),
                    -1,
                    524,
                    523,
                    524,
                    _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_OFF].getData(),
                    _editorFrmImages[EDITOR_GRAPHIC_SLIDER_MINUS_ON].getData(),
                    nullptr,
                    96);
                buttonSetCallbacks(gCharacterEditorSliderMinusBtn, _gsound_red_butt_press, nullptr);
            }
        }
    }
}

// 0x4365AC
static void characterEditorDrawCard()
{
    int graphicId;
    char* title;
    char* description;

    if (characterEditorSelectedItem < 0 || characterEditorSelectedItem >= 98) {
        return;
    }

    blitBufferToBuffer(_editorBackgroundFrmImage.getData() + (640 * 267) + 345, 277, 170, 640, gCharacterEditorWindowBuffer + (267 * 640) + 345, 640);

    if (characterEditorSelectedItem >= 0 && characterEditorSelectedItem < 7) {
        description = statGetDescription(characterEditorSelectedItem);
        title = statGetName(characterEditorSelectedItem);
        graphicId = statGetFrmId(characterEditorSelectedItem);
        characterEditorDrawCardWithOptions(graphicId, title, nullptr, description);
    } else if (characterEditorSelectedItem >= 7 && characterEditorSelectedItem < 10) {
        if (gCharacterEditorIsCreationMode) {
            switch (characterEditorSelectedItem) {
            case 7:
                // Character Points
                description = editorMessage(121);
                title = editorMessage(120);
                characterEditorDrawCardWithOptions(7, title, nullptr, description);
                break;
            }
        } else {
            switch (characterEditorSelectedItem) {
            case 7:
                description = pcStatGetDescription(PC_STAT_LEVEL);
                title = pcStatGetName(PC_STAT_LEVEL);
                characterEditorDrawCardWithOptions(7, title, nullptr, description);
                break;
            case 8:
                description = pcStatGetDescription(PC_STAT_EXPERIENCE);
                title = pcStatGetName(PC_STAT_EXPERIENCE);
                characterEditorDrawCardWithOptions(8, title, nullptr, description);
                break;
            case 9:
                // Next Level
                description = editorMessage(123);
                title = editorMessage(122);
                characterEditorDrawCardWithOptions(9, title, nullptr, description);
                break;
            }
        }
    } else if ((characterEditorSelectedItem >= 10 && characterEditorSelectedItem < 43) || (characterEditorSelectedItem >= 82 && characterEditorSelectedItem < 98)) {
        characterEditorDrawCardWithOptions(gCharacterEditorFolderCardFrmId, gCharacterEditorFolderCardTitle, gCharacterEditorFolderCardSubtitle, gCharacterEditorFolderCardDescription);
    } else if (characterEditorSelectedItem >= 43 && characterEditorSelectedItem < 51) {
        switch (characterEditorSelectedItem) {
        case EDITOR_HIT_POINTS:
            description = statGetDescription(STAT_MAXIMUM_HIT_POINTS);
            title = editorMessage(300);
            graphicId = statGetFrmId(STAT_MAXIMUM_HIT_POINTS);
            characterEditorDrawCardWithOptions(graphicId, title, nullptr, description);
            break;
        case EDITOR_POISONED:
            description = editorMessage(400);
            title = editorMessage(312);
            characterEditorDrawCardWithOptions(11, title, nullptr, description);
            break;
        case EDITOR_RADIATED:
            description = editorMessage(401);
            title = editorMessage(313);
            characterEditorDrawCardWithOptions(12, title, nullptr, description);
            break;
        case EDITOR_EYE_DAMAGE:
            description = editorMessage(402);
            title = editorMessage(314);
            characterEditorDrawCardWithOptions(13, title, nullptr, description);
            break;
        case EDITOR_CRIPPLED_RIGHT_ARM:
            description = editorMessage(403);
            title = editorMessage(315);
            characterEditorDrawCardWithOptions(14, title, nullptr, description);
            break;
        case EDITOR_CRIPPLED_LEFT_ARM:
            description = editorMessage(404);
            title = editorMessage(316);
            characterEditorDrawCardWithOptions(15, title, nullptr, description);
            break;
        case EDITOR_CRIPPLED_RIGHT_LEG:
            description = editorMessage(405);
            title = editorMessage(317);
            characterEditorDrawCardWithOptions(16, title, nullptr, description);
            break;
        case EDITOR_CRIPPLED_LEFT_LEG:
            description = editorMessage(406);
            title = editorMessage(318);
            characterEditorDrawCardWithOptions(17, title, nullptr, description);
            break;
        }
    } else if (characterEditorSelectedItem >= EDITOR_FIRST_DERIVED_STAT && characterEditorSelectedItem < 61) {
        int derivedStatIndex = characterEditorSelectedItem - 51;
        int stat = gCharacterEditorDerivedStatsMap[derivedStatIndex];
        description = statGetDescription(stat);
        title = statGetName(stat);
        graphicId = gCharacterEditorDerivedStatFrmIds[derivedStatIndex];
        characterEditorDrawCardWithOptions(graphicId, title, nullptr, description);
    } else if (characterEditorSelectedItem >= EDITOR_FIRST_SKILL && characterEditorSelectedItem < 79) {
        int skill = characterEditorSelectedItem - 61;
        const char* attributesDescription = skillGetAttributes(skill);

        char formatted[150]; // TODO: Size is probably wrong.
        const char* base = editorMessage(137);
        int defaultValue = skillGetDefaultValue(skill);
        snprintf(formatted, sizeof(formatted), "%s %d%% %s", base, defaultValue, attributesDescription);

        graphicId = skillGetFrmId(skill);
        title = skillGetName(skill);
        description = skillGetDescription(skill);
        characterEditorDrawCardWithOptions(graphicId, title, formatted, description);
    } else if (characterEditorSelectedItem >= 79 && characterEditorSelectedItem < 82) {
        switch (characterEditorSelectedItem) {
        case EDITOR_TAG_SKILL:
            if (gCharacterEditorIsCreationMode) {
                // Tag Skill
                description = editorMessage(145);
                title = editorMessage(144);
                characterEditorDrawCardWithOptions(27, title, nullptr, description);
            } else {
                // Skill Points
                description = editorMessage(131);
                title = editorMessage(130);
                characterEditorDrawCardWithOptions(27, title, nullptr, description);
            }
            break;
        case EDITOR_SKILLS:
            // Skills
            description = editorMessage(151);
            title = editorMessage(150);
            characterEditorDrawCardWithOptions(27, title, nullptr, description);
            break;
        case EDITOR_OPTIONAL_TRAITS:
            // Optional Traits
            description = editorMessage(147);
            title = editorMessage(146);
            characterEditorDrawCardWithOptions(27, title, nullptr, description);
            break;
        }
    }
}

constexpr int kIdentityWidth = 360;
constexpr int kIdentityHeight = 168;

static int characterEditorIdentityPrompt(const char* title)
{
    const int win = windowCreate((screenGetWidth() - kIdentityWidth) / 2,
        (screenGetHeight() - kIdentityHeight) / 2, kIdentityWidth, kIdentityHeight,
        256, WINDOW_MODAL | WINDOW_MOVE_ON_TOP);
    if (win == -1) return -1;

    auto* pixels = windowGetBuffer(win);
    bufferFill(pixels, kIdentityWidth, kIdentityHeight, kIdentityWidth, _colorTable[5283]);
    mainePaintWindow(pixels, kIdentityWidth, kIdentityHeight, true);
    maineWindowTrueColor(win, pixels, kIdentityWidth, kIdentityHeight, true);
    windowDrawText(win, title, 320, 20, 18, _colorTable[32308] | 0x2000000);
    return win;
}

static int characterEditorEditName()
{
    const int win = characterEditorIdentityPrompt("Character name");
    if (win == -1) return -1;

    MaineMenuButtonArt applyArt;
    MaineMenuButtonArt cancelArt;
    auto* pixels = windowGetBuffer(win);
    const int fieldColor = _colorTable[4227];
    bufferFill(pixels + 51 * kIdentityWidth + 20, 320, 42, kIdentityWidth, fieldColor);
    maineMenuButton(win, {20, 106, 155, 42}, "Apply", 500, applyArt);
    maineMenuButton(win, {185, 106, 155, 42}, "Cancel", KEY_ESCAPE, cancelArt);

    const int oldFont = fontGetCurrent();
    fontSetCurrent(101);
    char name[64];
    snprintf(name, sizeof(name), "%s", critterGetName(gDude));
    if (strcmp(name, "None") == 0) name[0] = '\0';
    if (_get_input_str(win, 500, name, 11, 29, 64, _colorTable[32308], fieldColor, 0) != -1 && name[0]) {
        dudeSetName(name);
        characterEditorDrawName();
    }
    fontSetCurrent(oldFont);
    windowDestroy(win);
    return 0;
}

static bool characterEditorChooseIdentityValue(const char* title, int value, int first, int last,
    const char* const* labels, int* chosen)
{
    const int win = characterEditorIdentityPrompt(title);
    if (win == -1) return false;

    const int oldFont = fontGetCurrent();
    fontSetCurrent(103);
    MaineMenuButtonArt leftArt;
    MaineMenuButtonArt rightArt;
    MaineMenuButtonArt applyArt;
    MaineMenuButtonArt cancelArt;
    maineMenuButton(win, {20, 53, 84, 42}, labels ? labels[0] : "Younger", 501, leftArt);
    maineMenuButton(win, {256, 53, 84, 42}, labels ? labels[1] : "Older", 502, rightArt);
    maineMenuButton(win, {20, 106, 155, 42}, "Apply", 500, applyArt);
    maineMenuButton(win, {185, 106, 155, 42}, "Cancel", KEY_ESCAPE, cancelArt);

    bool accepted = false;
    bool redraw = true;
    while (!_game_user_wants_to_quit) {
        sharedFpsLimiter.mark();
        if (redraw) {
            auto* pixels = windowGetBuffer(win);
            bufferFill(pixels + 53 * kIdentityWidth + 112, 136, 42, kIdentityWidth, _colorTable[4227]);
            char number[16];
            snprintf(number, sizeof(number), "%d", value);
            const char* text = labels ? labels[value - first] : number;
            const int x = 180 - fontGetStringWidth(text) / 2;
            fontDrawText(pixels + 65 * kIdentityWidth + x, text, 248 - x, kIdentityWidth, _colorTable[32308]);
            windowRefresh(win);
            redraw = false;
        }
        const int key = inputGetInput();
        if (key == KEY_ESCAPE) break;
        if (key == KEY_RETURN || key == 500) {
            accepted = true;
            break;
        }
        const int previous = value;
        if (key == 501) value = labels ? first : std::max(first, value - 1);
        if (key == 502) value = labels ? last : std::min(last, value + 1);
        if (key == KEY_ARROW_LEFT || key == KEY_ARROW_RIGHT) {
            value = labels ? (value == first ? last : first)
                           : std::clamp(value + (key == KEY_ARROW_LEFT ? -1 : 1), first, last);
        }
        if (!labels && (key == KEY_PLUS || key == KEY_UPPERCASE_N || key == KEY_ARROW_UP)) value = std::min(last, value + 1);
        if (!labels && (key == KEY_MINUS || key == KEY_UPPERCASE_J || key == KEY_ARROW_DOWN)) value = std::max(first, value - 1);
        redraw = previous != value;
        renderPresent();
        sharedFpsLimiter.throttle();
    }

    fontSetCurrent(oldFont);
    windowDestroy(win);
    if (accepted) *chosen = value;
    return accepted;
}

static int characterEditorEditAge()
{
    int age = critterGetStat(gDude, STAT_AGE);
    if (characterEditorChooseIdentityValue("Age", age, 16, 35, nullptr, &age)) {
        critterSetBaseStat(gDude, STAT_AGE, age);
        characterEditorDrawAge();
        characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
        characterEditorDrawDerivedStats();
    }
    return 0;
}

static void characterEditorEditGender()
{
    const char* labels[] = {"Male", "Female"};
    int gender = std::clamp(critterGetStat(gDude, STAT_GENDER), 0, 1);
    if (characterEditorChooseIdentityValue("Gender", gender, 0, 1, labels, &gender)) {
        critterSetBaseStat(gDude, STAT_GENDER, gender);
        characterEditorDrawGender();
        characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
        characterEditorDrawDerivedStats();
    }
}

// 0x4379BC
static void characterEditorAdjustPrimaryStat(int eventCode)
{
    _repFtime = 4;

    int savedRemainingCharacterPoints = gCharacterEditorRemainingCharacterPoints;

    if (!gCharacterEditorIsCreationMode) {
        return;
    }

    int incrementingStat = eventCode - 503;
    int decrementingStat = eventCode - 510;

    int v11 = 0;

    bool cont = true;
    do {
        sharedFpsLimiter.mark();

        _frame_time = getTicks();
        if (v11 <= 19.2) {
            v11++;
        }

        if (v11 == 1 || v11 > 19.2) {
            if (v11 > 19.2) {
                _repFtime++;
                if (_repFtime > 24) {
                    _repFtime = 24;
                }
            }

            if (eventCode >= 510) {
                int previousValue = critterGetStat(gDude, decrementingStat);
                if (critterDecBaseStat(gDude, decrementingStat) == 0) {
                    gCharacterEditorRemainingCharacterPoints++;
                } else {
                    cont = false;
                }

                characterEditorDrawPrimaryStat(decrementingStat, cont ? ANIMATE : 0, previousValue);
                characterEditorDrawBigNumber(126, 282, cont ? ANIMATE : 0, gCharacterEditorRemainingCharacterPoints, savedRemainingCharacterPoints, gCharacterEditorWindow);
                critterUpdateDerivedStats(gDude);
                characterEditorDrawDerivedStats();
                characterEditorDrawSkills(0);
                characterEditorSelectedItem = decrementingStat;
            } else {
                int previousValue = critterGetBaseStatWithTraitModifier(gDude, incrementingStat);
                previousValue += critterGetBonusStat(gDude, incrementingStat);
                if (gCharacterEditorRemainingCharacterPoints > 0 && previousValue < 10 && critterIncBaseStat(gDude, incrementingStat) == 0) {
                    gCharacterEditorRemainingCharacterPoints--;
                } else {
                    cont = false;
                }

                characterEditorDrawPrimaryStat(incrementingStat, cont ? ANIMATE : 0, previousValue);
                characterEditorDrawBigNumber(126, 282, cont ? ANIMATE : 0, gCharacterEditorRemainingCharacterPoints, savedRemainingCharacterPoints, gCharacterEditorWindow);
                critterUpdateDerivedStats(gDude);
                characterEditorDrawDerivedStats();
                characterEditorDrawSkills(0);
                characterEditorSelectedItem = incrementingStat;
            }

            windowRefresh(gCharacterEditorWindow);
        }

        if (v11 >= 19.2) {
            delay_ms(1000 / _repFtime - (getTicks() - _frame_time));
        } else {
            delay_ms(1000 / 24 - (getTicks() - _frame_time));
        }

        renderPresent();
        sharedFpsLimiter.throttle();
    } while (inputGetInput() != 518 && cont);

    characterEditorDrawCard();
}

// handle options dialog
//
// 0x437C08
static int characterEditorShowOptions()
{
    // NOTE: The following is a block of general purpose string buffers used in
    // this function. They are either store path, or strings from .msg files. I
    // don't know if such usage was intentional in the original code or it's a
    // result of some kind of compiler optimization.
    char string1[512];
    char string2[512];
    char string3[512];
    char string4[512];
    char string5[512];

    // Only two of the these blocks are used as a dialog body. Depending on the
    // dialog either 1 or 2 strings used from this array.
    const char* dialogBody[2] = {
        string5,
        string2,
    };

    if (gCharacterEditorIsCreationMode) {
        using ::maine::material_ui::Rect;
        constexpr int width = 540;
        constexpr int height = 350;
        constexpr int younger = 18600;
        constexpr int older = 18601;
        constexpr int male = 18602;
        constexpr int female = 18603;
        const auto rgb = [](int r, int g, int b) { return _colorTable[(r << 10) | (g << 5) | b]; };
        const ::maine::material_ui::Colors steel{
            rgb(4, 3, 2), rgb(8, 6, 4), rgb(12, 9, 6), rgb(5, 4, 3),
            rgb(14, 8, 4), rgb(19, 12, 7), 0, 0, 0, rgb(20, 15, 10)
        };
        const int win = windowCreate((screenGetWidth() - width) / 2,
            (screenGetHeight() - height) / 2, width, height, steel.edge,
            WINDOW_MODAL | WINDOW_MOVE_ON_TOP | WINDOW_HIDDEN);
        if (win == -1) {
            return -1;
        }
        auto* pixels = windowGetBuffer(win);
        if (pixels == nullptr) {
            windowDestroy(win);
            return -1;
        }

        const int oldFont = fontGetCurrent();
        bool panelRegistered = false;
        const auto redraw = [&] {
            fontSetCurrent(103);
            ::maine::material_ui::texture(pixels, width, width, height,
                {0, 0, width, height}, steel, false);
            mainePaintWindow(pixels, width, height, true);
            if (!panelRegistered) {
                panelRegistered = maineWindowTrueColor(win, pixels, width, height, true);
            }
            const auto text = [&](int x, int y, const char* label) {
                fontDrawText(pixels + y * width + x, label, width - x - 14,
                    width, rgb(29, 27, 21));
            };
            text(18, 14, "Character Setup");
            char summary[128];
            const char* gender = editorMessage(645 + critterGetStat(gDude, STAT_GENDER));
            snprintf(summary, sizeof(summary), "Age %d   |   %s",
                critterGetStat(gDude, STAT_AGE), gender);
            text(18, 52, summary);
            snprintf(summary, sizeof(summary), "HP %d   |   AP %d   |   Carry weight %d",
                critterGetStat(gDude, STAT_MAXIMUM_HIT_POINTS),
                critterGetStat(gDude, STAT_MAXIMUM_ACTION_POINTS),
                critterGetStat(gDude, STAT_CARRY_WEIGHT));
            text(18, 136, summary);
            snprintf(summary, sizeof(summary), "Armor %d   |   Sequence %d   |   Critical %d%%",
                critterGetStat(gDude, STAT_ARMOR_CLASS),
                critterGetStat(gDude, STAT_SEQUENCE),
                critterGetStat(gDude, STAT_CRITICAL_CHANCE));
            text(18, 163, summary);
            windowRefresh(win);
        };
        const struct {
            Rect rect;
            const char* label;
            int key;
        } controls[] = {
            {{18, 80, 120, 42}, "Age -", younger},
            {{146, 80, 120, 42}, "Age +", older},
            {{274, 80, 120, 42}, "Male", male},
            {{402, 80, 120, 42}, "Female", female},
            {{18, 202, 248, 42}, "Save character", 500},
            {{274, 202, 248, 42}, "Load character", 501},
            {{18, 252, 248, 42}, "Export character sheet", 502},
            {{274, 252, 248, 42}, "Reset character", 503},
            {{18, 300, 504, 40}, "Return to creation", 504},
        };
        MaineMenuButtonArt buttons[sizeof(controls) / sizeof(controls[0])];
        for (unsigned i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i) {
            const auto& control = controls[i];
            if (maineMenuButton(win, control.rect, control.label, control.key, buttons[i]) == -1) {
                windowDestroy(win);
                fontSetCurrent(oldFont);
                return -1;
            }
        }
        windowShow(win);
        redraw();

        int rc = 0;
        while (rc == 0) {
            sharedFpsLimiter.mark();

            int keyCode = inputGetInput();

            if (_game_user_wants_to_quit != 0) {
                rc = 2;
            } else if (keyCode == 504) {
                rc = 2;
            } else if (keyCode == KEY_RETURN || keyCode == KEY_UPPERCASE_D || keyCode == KEY_LOWERCASE_D) {
                // DONE
                rc = 2;
                soundPlayFile("ib1p1xx1");
            } else if (keyCode == KEY_ESCAPE) {
                rc = 2;
            } else if (keyCode == younger || keyCode == older) {
                if (keyCode == younger) {
                    critterDecBaseStat(gDude, STAT_AGE);
                } else {
                    critterIncBaseStat(gDude, STAT_AGE);
                }
                critterUpdateDerivedStats(gDude);
            } else if (keyCode == male || keyCode == female) {
                critterSetBaseStat(gDude, STAT_GENDER, keyCode == male ? 0 : 1);
                _proto_dude_update_gender();
            } else if (keyCode == 503 || keyCode == KEY_UPPERCASE_E || keyCode == KEY_LOWERCASE_E) {
                // ERASE
                strcpy(string5, editorMessage(605));
                strcpy(string2, editorMessage(606));

                if (showDialogBox(nullptr, dialogBody, 2, 169, 126, _colorTable[992], nullptr, _colorTable[992], DIALOG_BOX_YES_NO) != 0) {
                    _ResetPlayer();
                    skillsGetTagged(gCharacterEditorTempTaggedSkills, NUM_TAGGED_SKILLS);

                    int taggedSkillCount = 0;
                    for (int index = 3; index >= 0; index--) {
                        if (gCharacterEditorTempTaggedSkills[index] != -1) {
                            break;
                        }
                        taggedSkillCount++;
                    }

                    if (gCharacterEditorIsCreationMode) {
                        taggedSkillCount--;
                    }

                    gCharacterEditorTaggedSkillCount = taggedSkillCount;

                    traitsGetSelected(&gCharacterEditorTempTraits[0], &gCharacterEditorTempTraits[1]);

                    int traitCount = 0;
                    for (int index = 1; index >= 0; index--) {
                        if (gCharacterEditorTempTraits[index] != -1) {
                            break;
                        }
                        traitCount++;
                    }

                    gCharacterEditorTempTraitCount = traitCount;
                    critterUpdateDerivedStats(gDude);
                    characterEditorResetScreen();
                }
            } else if (keyCode == 502 || keyCode == KEY_UPPERCASE_P || keyCode == KEY_LOWERCASE_P) {
                // PRINT TO FILE
                string4[0] = '\0';

                strcat(string4, "*.");
                strcat(string4, "TXT");

                char** fileList;
                int fileListLength = fileNameListInit(string4, &fileList, 0, 0);
                if (fileListLength != -1) {
                    // PRINT
                    strcpy(string1, editorMessage(616));

                    // PRINT TO FILE
                    strcpy(string4, editorMessage(602));

                    if (showSaveFileDialog(string4, fileList, string1, fileListLength, 168, 80, 0) == 0) {
                        strcat(string1, ".");
                        strcat(string1, "TXT");

                        string4[0] = '\0';
                        strcat(string4, string1);

                        if (characterFileExists(string4)) {
                            // already exists
                            snprintf(string4, sizeof(string4),
                                "%s %s",
                                compat_strupr(string1),
                                editorMessage(609));

                            strcpy(string5, editorMessage(610));

                            if (showDialogBox(string4, dialogBody, 1, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], 0x10) != 0) {
                                rc = 1;
                            } else {
                                rc = 0;
                            }
                        } else {
                            rc = 1;
                        }

                        if (rc != 0) {
                            string4[0] = '\0';
                            strcat(string4, string1);

                            if (characterPrintToFile(string4) == 0) {
                                snprintf(string4, sizeof(string4),
                                    "%s%s",
                                    compat_strupr(string1),
                                    editorMessage(607));
                                showDialogBox(string4, nullptr, 0, 169, 126, _colorTable[992], nullptr, _colorTable[992], 0);
                            } else {
                                soundPlayFile("iisxxxx1");

                                snprintf(string4, sizeof(string4),
                                    "%s%s%s",
                                    editorMessage(611),
                                    compat_strupr(string1),
                                    "!");
                                showDialogBox(string4, nullptr, 0, 169, 126, _colorTable[32328], nullptr, _colorTable[992], 0x01);
                            }
                        }
                    }

                    fileNameListFree(&fileList, 0);
                } else {
                    soundPlayFile("iisxxxx1");

                    strcpy(string4, editorMessage(615));
                    showDialogBox(string4, nullptr, 0, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);

                    rc = 0;
                }
            } else if (keyCode == 501 || keyCode == KEY_UPPERCASE_L || keyCode == KEY_LOWERCASE_L) {
                // LOAD
                string4[0] = '\0';
                strcat(string4, "*.");
                strcat(string4, "GCD");

                char** fileNameList;
                int fileNameListLength = fileNameListInit(string4, &fileNameList, 0, 0);
                if (fileNameListLength != -1) {
                    // NOTE: This value is not copied as in save dialog.
                    char* title = editorMessage(601);
                    int loadFileDialogRc = showLoadFileDialog(title, fileNameList, string3, fileNameListLength, 168, 80, 0);
                    if (loadFileDialogRc == -1) {
                        fileNameListFree(&fileNameList, 0);
                        // FIXME: This branch ignores cleanup at the end of the loop.
                        return -1;
                    }

                    if (loadFileDialogRc == 0) {
                        string4[0] = '\0';
                        strcat(string4, string3);

                        int oldRemainingCharacterPoints = gCharacterEditorRemainingCharacterPoints;

                        _ResetPlayer();

                        if (gcdLoad(string4) == 0) {
                            critterUpdateDerivedStats(gDude);
                            pcStatsReset();
                            for (int stat = 0; stat < SAVEABLE_STAT_COUNT; stat++) {
                                critterSetBonusStat(gDude, stat, 0);
                            }
                            perksReset();
                            critterUpdateDerivedStats(gDude);
                            skillsGetTagged(gCharacterEditorTempTaggedSkills, 4);

                            int taggedSkillCount = 0;
                            for (int index = 3; index >= 0; index--) {
                                if (gCharacterEditorTempTaggedSkills[index] != -1) {
                                    break;
                                }
                                taggedSkillCount++;
                            }

                            if (gCharacterEditorIsCreationMode) {
                                taggedSkillCount--;
                            }

                            gCharacterEditorTaggedSkillCount = taggedSkillCount;

                            traitsGetSelected(&(gCharacterEditorTempTraits[0]), &(gCharacterEditorTempTraits[1]));

                            int traitCount = 0;
                            for (int index = 1; index >= 0; index--) {
                                if (gCharacterEditorTempTraits[index] != -1) {
                                    break;
                                }
                                traitCount++;
                            }

                            gCharacterEditorTempTraitCount = traitCount;

                            critterUpdateDerivedStats(gDude);

                            critterAdjustHitPoints(gDude, 1000);

                            rc = 1;
                        } else {
                            characterEditorRestorePlayer();
                            gCharacterEditorRemainingCharacterPoints = oldRemainingCharacterPoints;
                            critterAdjustHitPoints(gDude, 1000);
                            soundPlayFile("iisxxxx1");

                            strcpy(string4, editorMessage(612));
                            strcat(string4, string3);
                            strcat(string4, "!");

                            showDialogBox(string4, nullptr, 0, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);
                        }

                        characterEditorResetScreen();
                    }

                    fileNameListFree(&fileNameList, 0);
                } else {
                    soundPlayFile("iisxxxx1");

                    // Error reading file list!
                    strcpy(string4, editorMessage(615));
                    rc = 0;

                    showDialogBox(string4, nullptr, 0, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);
                }
            } else if (keyCode == 500 || keyCode == KEY_UPPERCASE_S || keyCode == KEY_LOWERCASE_S) {
                // SAVE
                string4[0] = '\0';
                strcat(string4, "*.");
                strcat(string4, "GCD");

                char** fileNameList;
                int fileNameListLength = fileNameListInit(string4, &fileNameList, 0, 0);
                if (fileNameListLength != -1) {
                    strcpy(string1, editorMessage(617));
                    strcpy(string4, editorMessage(600));

                    if (showSaveFileDialog(string4, fileNameList, string1, fileNameListLength, 168, 80, 0) == 0) {
                        strcat(string1, ".");
                        strcat(string1, "GCD");

                        string4[0] = '\0';
                        strcat(string4, string1);

                        bool shouldSave;
                        if (characterFileExists(string4)) {
                            snprintf(string4, sizeof(string4), "%s %s",
                                compat_strupr(string1),
                                editorMessage(609));
                            strcpy(string5, editorMessage(610));

                            if (showDialogBox(string4, dialogBody, 1, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], DIALOG_BOX_YES_NO) != 0) {
                                shouldSave = true;
                            } else {
                                shouldSave = false;
                            }
                        } else {
                            shouldSave = true;
                        }

                        if (shouldSave) {
                            skillsSetTagged(gCharacterEditorTempTaggedSkills, 4);
                            traitsSetSelected(gCharacterEditorTempTraits[0], gCharacterEditorTempTraits[1]);

                            string4[0] = '\0';
                            strcat(string4, string1);

                            if (gcdSave(string4) != 0) {
                                soundPlayFile("iisxxxx1");
                                snprintf(string4, sizeof(string4), "%s%s!",
                                    compat_strupr(string1),
                                    editorMessage(611));
                                showDialogBox(string4, nullptr, 0, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], DIALOG_BOX_LARGE);
                                rc = 0;
                            } else {
                                snprintf(string4, sizeof(string4), "%s%s",
                                    compat_strupr(string1),
                                    editorMessage(607));
                                showDialogBox(string4, nullptr, 0, 169, 126, _colorTable[992], nullptr, _colorTable[992], DIALOG_BOX_LARGE);
                                rc = 1;
                            }
                        }
                    }

                    fileNameListFree(&fileNameList, 0);
                } else {
                    soundPlayFile("iisxxxx1");

                    // Error reading file list!
                    char* msg = editorMessage(615);
                    showDialogBox(msg, nullptr, 0, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);

                    rc = 0;
                }
            }

            if (keyCode != -1) {
                redraw();
            }
            renderPresent();
            sharedFpsLimiter.throttle();
        }

        windowDestroy(win);
        fontSetCurrent(oldFont);

        return 0;
    }

    // Character Editor is not in creation mode - this button is only for
    // printing character details.

    char pattern[512];
    strcpy(pattern, "*.TXT");

    char** fileNames;
    int filesCount = fileNameListInit(pattern, &fileNames, 0, 0);
    if (filesCount == -1) {
        soundPlayFile("iisxxxx1");

        // Error reading file list!
        strcpy(pattern, editorMessage(615));
        showDialogBox(pattern, nullptr, 0, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);
        return 0;
    }

    // PRINT
    char fileName[512];
    strcpy(fileName, editorMessage(616));

    char title[512];
    strcpy(title, editorMessage(602));

    if (showSaveFileDialog(title, fileNames, fileName, filesCount, 168, 80, 0) == 0) {
        strcat(fileName, ".TXT");

        title[0] = '\0';
        strcat(title, fileName);

        int v42 = 0;
        if (characterFileExists(title)) {
            snprintf(title, sizeof(title),
                "%s %s",
                compat_strupr(fileName),
                editorMessage(609));

            char line2[512];
            strcpy(line2, editorMessage(610));

            const char* lines[] = { line2 };
            v42 = showDialogBox(title, lines, 1, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], 0x10);
            if (v42) {
                v42 = 1;
            }
        } else {
            v42 = 1;
        }

        if (v42) {
            title[0] = '\0';
            strcpy(title, fileName);

            if (characterPrintToFile(title) != 0) {
                soundPlayFile("iisxxxx1");

                snprintf(title, sizeof(title),
                    "%s%s%s",
                    editorMessage(611),
                    compat_strupr(fileName),
                    "!");
                showDialogBox(title, nullptr, 0, 169, 126, _colorTable[32328], nullptr, _colorTable[32328], 1);
            }
        }
    }

    fileNameListFree(&fileNames, 0);

    return 0;
}

// 0x4390B4
static bool characterFileExists(const char* fname)
{
    File* stream = fileOpen(fname, "rb");
    if (stream == nullptr) {
        return false;
    }

    fileClose(stream);
    return true;
}

// 0x4390D0
static int characterPrintToFile(const char* fileName)
{
    File* stream = fileOpen(fileName, "wt");
    if (stream == nullptr) {
        return -1;
    }

    fileWriteString("\n", stream);
    fileWriteString("\n", stream);

    char title1[256];
    char title2[256];
    char title3[256];
    char padding[256];

    // FALLOUT
    strcpy(title1, editorMessage(620));

    // NOTE: Uninline.
    padding[0] = '\0';
    _AddSpaces(padding, (80 - static_cast<int>(strlen(title1))) / 2 - 2);

    strcat(padding, title1);
    strcat(padding, "\n");
    fileWriteString(padding, stream);

    // VAULT-13 PERSONNEL RECORD
    strcpy(title1, editorMessage(621));

    // NOTE: Uninline.
    padding[0] = '\0';
    _AddSpaces(padding, (80 - static_cast<int>(strlen(title1))) / 2 - 2);

    strcat(padding, title1);
    strcat(padding, "\n");
    fileWriteString(padding, stream);

    int month;
    int day;
    int year;
    gameTimeGetDate(&month, &day, &year);

    snprintf(title1, sizeof(title1), "%.2d %s %d  %.4d %s",
        day,
        editorMessage(500 + month - 1),
        year,
        gameTimeGetHour(),
        editorMessage(622));

    // NOTE: Uninline.
    padding[0] = '\0';
    _AddSpaces(padding, (80 - static_cast<int>(strlen(title1))) / 2 - 2);

    strcat(padding, title1);
    strcat(padding, "\n");
    fileWriteString(padding, stream);

    // Blank line
    fileWriteString("\n", stream);

    // Name
    snprintf(title1, sizeof(title1),
        "%s %s",
        editorMessage(642),
        critterGetName(gDude));

    int paddingLength = 27 - static_cast<int>(strlen(title1));
    if (paddingLength > 0) {
        // NOTE: Uninline.
        padding[0] = '\0';
        _AddSpaces(padding, paddingLength);

        strcat(title1, padding);
    }

    // Age
    snprintf(title2, sizeof(title2),
        "%s%s %d",
        title1,
        editorMessage(643),
        critterGetStat(gDude, STAT_AGE));

    // Gender
    snprintf(title3, sizeof(title3),
        "%s%s %s",
        title2,
        editorMessage(644),
        editorMessage(645 + critterGetStat(gDude, STAT_GENDER)));

    fileWriteString(title3, stream);
    fileWriteString("\n", stream);

    snprintf(title1, sizeof(title1),
        "%s %.2d %s %s ",
        editorMessage(647),
        pcGetStat(PC_STAT_LEVEL),
        editorMessage(648),
        _itostndn(pcGetStat(PC_STAT_EXPERIENCE), title3));

    paddingLength = 12 - static_cast<int>(strlen(title3));
    if (paddingLength > 0) {
        // NOTE: Uninline.
        padding[0] = '\0';
        _AddSpaces(padding, paddingLength);

        strcat(title1, padding);
    }

    snprintf(title2, sizeof(title2),
        "%s%s %s",
        title1,
        editorMessage(649),
        _itostndn(pcGetExperienceForNextLevel(), title3));
    fileWriteString(title2, stream);
    fileWriteString("\n", stream);
    fileWriteString("\n", stream);

    // Statistics
    snprintf(title1, sizeof(title1), "%s\n", editorMessage(623));

    // Strength / Hit Points / Sequence
    //
    // FIXME: There is bug - it shows strength instead of sequence.
    snprintf(title1, sizeof(title1),
        "%s %.2d %s %.3d/%.3d %s %.2d",
        editorMessage(624),
        critterGetStat(gDude, STAT_STRENGTH),
        editorMessage(625),
        critterGetHitPoints(gDude),
        critterGetStat(gDude, STAT_MAXIMUM_HIT_POINTS),
        editorMessage(626),
        critterGetStat(gDude, STAT_STRENGTH));
    fileWriteString(title1, stream);
    fileWriteString("\n", stream);

    // Perception / Armor Class / Healing Rate
    snprintf(title1, sizeof(title1),
        "%s %.2d %s %.3d %s %.2d",
        editorMessage(627),
        critterGetStat(gDude, STAT_PERCEPTION),
        editorMessage(628),
        critterGetStat(gDude, STAT_ARMOR_CLASS),
        editorMessage(629),
        critterGetStat(gDude, STAT_HEALING_RATE));
    fileWriteString(title1, stream);
    fileWriteString("\n", stream);

    // Endurance / Action Points / Critical Chance
    snprintf(title1, sizeof(title1),
        "%s %.2d %s %.2d %s %.3d%%",
        editorMessage(630),
        critterGetStat(gDude, STAT_ENDURANCE),
        editorMessage(631),
        critterGetStat(gDude, STAT_MAXIMUM_ACTION_POINTS),
        editorMessage(632),
        critterGetStat(gDude, STAT_CRITICAL_CHANCE));
    fileWriteString(title1, stream);
    fileWriteString("\n", stream);

    // SFALL: Display melee damage without "Bonus HtH Damage" bonus.
    int meleeDamage = critterGetStat(gDude, STAT_MELEE_DAMAGE);
    if (!damageModGetDisplayBonusDamage()) {
        meleeDamage -= 2 * perkGetRank(gDude, PERK_BONUS_HTH_DAMAGE);
    }

    // Charisma / Melee Damage / Carry Weight
    snprintf(title1, sizeof(title1),
        "%s %.2d %s %.2d %s %.3d lbs.",
        editorMessage(633),
        critterGetStat(gDude, STAT_CHARISMA),
        editorMessage(634),
        meleeDamage,
        editorMessage(635),
        critterGetStat(gDude, STAT_CARRY_WEIGHT));
    fileWriteString(title1, stream);
    fileWriteString("\n", stream);

    // Intelligence / Damage Resistance
    snprintf(title1, sizeof(title1),
        "%s %.2d %s %.3d%%",
        editorMessage(636),
        critterGetStat(gDude, STAT_INTELLIGENCE),
        editorMessage(637),
        critterGetStat(gDude, STAT_DAMAGE_RESISTANCE));
    fileWriteString(title1, stream);
    fileWriteString("\n", stream);

    // Agility / Radiation Resistance
    snprintf(title1, sizeof(title1),
        "%s %.2d %s %.3d%%",
        editorMessage(638),
        critterGetStat(gDude, STAT_AGILITY),
        editorMessage(639),
        critterGetStat(gDude, STAT_RADIATION_RESISTANCE));
    fileWriteString(title1, stream);
    fileWriteString("\n", stream);

    // Luck / Poison Resistance
    snprintf(title1, sizeof(title1),
        "%s %.2d %s %.3d%%",
        editorMessage(640),
        critterGetStat(gDude, STAT_LUCK),
        editorMessage(641),
        critterGetStat(gDude, STAT_POISON_RESISTANCE));
    fileWriteString(title1, stream);
    fileWriteString("\n", stream);

    fileWriteString("\n", stream);
    fileWriteString("\n", stream);

    if (gCharacterEditorTempTraits[0] != -1) {
        // ::: Traits :::
        snprintf(title1, sizeof(title1), "%s\n", editorMessage(650));
        fileWriteString(title1, stream);

        // NOTE: The original code does not use loop, or it was optimized away.
        for (int index = 0; index < TRAITS_MAX_SELECTED_COUNT; index++) {
            if (gCharacterEditorTempTraits[index] != -1) {
                snprintf(title1, sizeof(title1), "  %s", traitGetName(gCharacterEditorTempTraits[index]));
                fileWriteString(title1, stream);
                fileWriteString("\n", stream);
            }
        }
    }

    int perk = 0;
    for (; perk < PERK_COUNT; perk++) {
        if (perkGetRank(gDude, perk) != 0) {
            break;
        }
    }

    if (perk < PERK_COUNT) {
        // ::: Perks :::
        snprintf(title1, sizeof(title1), "%s\n", editorMessage(651));
        fileWriteString(title1, stream);

        for (perk = 0; perk < PERK_COUNT; perk++) {
            int rank = perkGetRank(gDude, perk);
            if (rank != 0) {
                if (rank == 1) {
                    snprintf(title1, sizeof(title1), "  %s", perkGetName(perk));
                } else {
                    snprintf(title1, sizeof(title1), "  %s (%d)", perkGetName(perk), rank);
                }

                fileWriteString(title1, stream);
                fileWriteString("\n", stream);
            }
        }
    }

    fileWriteString("\n", stream);

    // ::: Karma :::
    snprintf(title1, sizeof(title1), "%s\n", editorMessage(652));
    fileWriteString(title1, stream);

    for (int index = 0; index < gKarmaEntriesLength; index++) {
        KarmaEntry* karmaEntry = &(gKarmaEntries[index]);
        if (maineOldMark(karmaEntry->gvar)) {
            continue;
        }
        if (karmaEntry->gvar == GVAR_PLAYER_REPUTATION) {
            int reputation = 0;
            for (; reputation < gGenericReputationEntriesLength; reputation++) {
                GenericReputationEntry* reputationDescription = &(gGenericReputationEntries[reputation]);
                if (gGameGlobalVars[GVAR_PLAYER_REPUTATION] >= reputationDescription->threshold) {
                    break;
                }
            }

            if (reputation < gGenericReputationEntriesLength) {
                GenericReputationEntry* reputationDescription = &(gGenericReputationEntries[reputation]);
                snprintf(title1, sizeof(title1),
                    "  Standing: %s (%s)",
                    compat_itoa(gGameGlobalVars[GVAR_PLAYER_REPUTATION], title2, 10),
                    editorMessage(reputationDescription->name));
                fileWriteString(title1, stream);
                fileWriteString("\n", stream);
            }
        } else {
            if (gGameGlobalVars[karmaEntry->gvar] != 0) {
                snprintf(title1, sizeof(title1), "  %s", editorMessage(karmaEntry->name));
                fileWriteString(title1, stream);
                fileWriteString("\n", stream);
            }
        }
    }

    bool hasTownReputationHeading = false;
    // SFALL
    for (int index = 0; index < gCustomTownReputationEntries.size(); index++) {
        const TownReputationEntry* pair = &(gCustomTownReputationEntries[index]);
        if (wmAreaIsKnown(pair->city)) {
            if (!hasTownReputationHeading) {
                fileWriteString("\n", stream);

                // ::: Reputation :::
                snprintf(title1, sizeof(title1), "%s\n", editorMessage(657));
                fileWriteString(title1, stream);
                hasTownReputationHeading = true;
            }

            wmGetAreaIdxName(pair->city, title2);

            int townReputation = gGameGlobalVars[pair->gvar];

            int townReputationMessageId;

            if (townReputation < -30) {
                townReputationMessageId = 2006; // Vilified
            } else if (townReputation < -15) {
                townReputationMessageId = 2005; // Hated
            } else if (townReputation < 0) {
                townReputationMessageId = 2004; // Antipathy
            } else if (townReputation == 0) {
                townReputationMessageId = 2003; // Neutral
            } else if (townReputation < 15) {
                townReputationMessageId = 2002; // Accepted
            } else if (townReputation < 30) {
                townReputationMessageId = 2001; // Liked
            } else {
                townReputationMessageId = 2000; // Idolized
            }

            snprintf(title1, sizeof(title1),
                "  %s: %s",
                title2,
                editorMessage(townReputationMessageId));
            fileWriteString(title1, stream);
            fileWriteString("\n", stream);
        }
    }

    bool hasAddictionsHeading = false;
    for (int index = 0; index < ADDICTION_REPUTATION_COUNT; index++) {
        if (gGameGlobalVars[gAddictionReputationVars[index]] != 0) {
            if (!hasAddictionsHeading) {
                fileWriteString("\n", stream);

                // ::: Addictions :::
                snprintf(title1, sizeof(title1), "%s\n", editorMessage(656));
                fileWriteString(title1, stream);
                hasAddictionsHeading = true;
            }

            snprintf(title1, sizeof(title1),
                "  %s",
                editorMessage(1004 + index));
            fileWriteString(title1, stream);
            fileWriteString("\n", stream);
        }
    }

    fileWriteString("\n", stream);

    // ::: Skills ::: / ::: Kills :::
    snprintf(title1, sizeof(title1), "%s\n", editorMessage(653));
    fileWriteString(title1, stream);

    int killType = 0;
    for (int skill = 0; skill < SKILL_COUNT; skill++) {
        snprintf(title1, sizeof(title1), "%s ", skillGetName(skill));

        // NOTE: Uninline.
        _AddDots(title1 + strlen(title1), 16 - static_cast<int>(strlen(title1)));

        bool hasKillType = false;

        for (; killType < KILL_TYPE_COUNT; killType++) {
            int killsCount = killsGetByType(killType);
            if (killsCount > 0) {
                snprintf(title2, sizeof(title2), "%s ", killTypeGetName(killType));

                // NOTE: Uninline.
                _AddDots(title2 + strlen(title2), 16 - static_cast<int>(strlen(title2)));

                snprintf(title3, sizeof(title3),
                    "  %s %.3d%%        %s %.3d\n",
                    title1,
                    skillGetValue(gDude, skill),
                    title2,
                    killsCount);
                hasKillType = true;
                break;
            }
        }

        if (!hasKillType) {
            snprintf(title3, sizeof(title3),
                "  %s %.3d%%\n",
                title1,
                skillGetValue(gDude, skill));
        }
    }

    fileWriteString("\n", stream);
    fileWriteString("\n", stream);

    // ::: Inventory :::
    snprintf(title1, sizeof(title1), "%s\n", editorMessage(654));
    fileWriteString(title1, stream);

    Inventory* inventory = &(gDude->data.inventory);
    for (int index = 0; index < inventory->length; index += 3) {
        title1[0] = '\0';

        for (int column = 0; column < 3; column++) {
            int inventoryItemIndex = index + column;
            if (inventoryItemIndex >= inventory->length) {
                break;
            }

            InventoryItem* inventoryItem = &(inventory->items[inventoryItemIndex]);

            snprintf(title2, sizeof(title2),
                "  %sx %s",
                _itostndn(inventoryItem->quantity, title3),
                objectGetName(inventoryItem->item));

            int length = 25 - static_cast<int>(strlen(title2));
            if (length < 0) {
                length = 0;
            }

            _AddSpaces(title2, length);

            strcat(title1, title2);
        }

        strcat(title1, "\n");
        fileWriteString(title1, stream);
    }

    fileWriteString("\n", stream);

    // Total Weight:
    snprintf(title1, sizeof(title1),
        "%s %d lbs.",
        editorMessage(655),
        objectGetInventoryWeight(gDude));
    fileWriteString(title1, stream);

    fileWriteString("\n", stream);
    fileWriteString("\n", stream);
    fileWriteString("\n", stream);
    fileClose(stream);

    return 0;
}

// 0x43A55C
static char* _AddSpaces(char* string, int length)
{
    char* pch = string + strlen(string);

    for (int index = 0; index < length; index++) {
        *pch++ = ' ';
    }

    *pch = '\0';

    return string;
}

// NOTE: Inlined.
//
// 0x43A58C
static char* _AddDots(char* string, int length)
{
    char* pch = string + strlen(string);

    for (int index = 0; index < length; index++) {
        *pch++ = '.';
    }

    *pch = '\0';

    return string;
}

// 0x43A4BC
static void characterEditorResetScreen()
{
    characterEditorSelectedItem = 0;
    gCharacterEditorCurrentSkill = 0;
    gCharacterEditorSkillValueAdjustmentSliderY = 27;
    characterEditorWindowSelectedFolder = 0;

    if (gCharacterEditorIsCreationMode) {
        characterEditorDrawBigNumber(126, 282, 0, gCharacterEditorRemainingCharacterPoints, 0, gCharacterEditorWindow);
    } else {
        characterEditorDrawFolders();
        characterEditorDrawPcStats();
    }

    characterEditorDrawName();
    characterEditorDrawAge();
    characterEditorDrawGender();
    characterEditorDrawOptionalTraits();
    characterEditorDrawSkills(0);
    characterEditorDrawPrimaryStat(7, 0, 0);
    characterEditorDrawDerivedStats();
    characterEditorDrawCard();
    windowRefresh(gCharacterEditorWindow);
}

// 0x43A5BC
static void characterEditorRegisterInfoAreas()
{
    buttonCreate(gCharacterEditorWindow, 19, 38, 125, 227, -1, -1, 525, -1, nullptr, nullptr, nullptr, 0);
    buttonCreate(gCharacterEditorWindow, 28, 280, 124, 32, -1, -1, 526, -1, nullptr, nullptr, nullptr, 0);

    if (gCharacterEditorIsCreationMode) {
        buttonCreate(gCharacterEditorWindow, 52, 324, 169, 20, -1, -1, 533, -1, nullptr, nullptr, nullptr, 0);
        buttonCreate(gCharacterEditorWindow, 47, 353, 245, 100, -1, -1, 534, -1, nullptr, nullptr, nullptr, 0);
    } else {
        buttonCreate(gCharacterEditorWindow, 28, 363, 283, 105, -1, -1, 527, -1, nullptr, nullptr, nullptr, 0);
    }

    buttonCreate(gCharacterEditorWindow, 191, 41, 122, 110, -1, -1, 528, -1, nullptr, nullptr, nullptr, 0);
    buttonCreate(gCharacterEditorWindow, 191, 175, 122, 135, -1, -1, 529, -1, nullptr, nullptr, nullptr, 0);
    buttonCreate(gCharacterEditorWindow, 376, 5, 223, 20, -1, -1, 530, -1, nullptr, nullptr, nullptr, 0);
    buttonCreate(gCharacterEditorWindow, 370, 27, 223, 195, -1, -1, 531, -1, nullptr, nullptr, nullptr, 0);
    buttonCreate(gCharacterEditorWindow, 396, 228, 171, 25, -1, -1, 532, -1, nullptr, nullptr, nullptr, 0);
}

// copy character to editor
//
// 0x43A7DC
static void characterEditorSavePlayer()
{
    Proto* proto;
    protoGetProto(gDude->pid, &proto);
    critterProtoDataCopy(&gCharacterEditorDudeDataBackup, &(proto->critter.data));

    gCharacterEditorHitPointsBackup = critterGetHitPoints(gDude);

    strncpy(gCharacterEditorNameBackup, critterGetName(gDude), 32);

    gCharacterEditorLastLevelBackup = gCharacterEditorLastLevel;
    for (int perk = 0; perk < PERK_COUNT; perk++) {
        gCharacterEditorPerksBackup[perk] = perkGetRank(gDude, perk);
    }

    gCharacterEditorHasFreePerkBackup = gCharacterEditorHasFreePerk;

    gCharacterEditorUnspentSkillPointsBackup = pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS);

    skillsGetTagged(gCharacterEditorTaggedSkillsBackup, NUM_TAGGED_SKILLS);

    traitsGetSelected(&(gCharacterEditorOptionalTraitsBackup[0]), &(gCharacterEditorOptionalTraitsBackup[1]));

    for (int skill = 0; skill < SKILL_COUNT; skill++) {
        gCharacterEditorSkillsBackup[skill] = skillGetValue(gDude, skill);
    }
}

// copy editor to character
//
// 0x43A8BC
static void characterEditorRestorePlayer()
{
    Proto* proto;
    int i;
    int v3;
    int cur_hp;

    _pop_perks();

    protoGetProto(gDude->pid, &proto);
    critterProtoDataCopy(&(proto->critter.data), &gCharacterEditorDudeDataBackup);

    dudeSetName(gCharacterEditorNameBackup);

    gCharacterEditorLastLevel = gCharacterEditorLastLevelBackup;
    gCharacterEditorHasFreePerk = gCharacterEditorHasFreePerkBackup;

    pcSetStat(PC_STAT_UNSPENT_SKILL_POINTS, gCharacterEditorUnspentSkillPointsBackup);

    skillsSetTagged(gCharacterEditorTaggedSkillsBackup, NUM_TAGGED_SKILLS);

    traitsSetSelected(gCharacterEditorOptionalTraitsBackup[0], gCharacterEditorOptionalTraitsBackup[1]);

    skillsGetTagged(gCharacterEditorTempTaggedSkills, NUM_TAGGED_SKILLS);

    i = 4;
    v3 = 0;
    for (v3 = 0; v3 < 4; v3++) {
        if (gCharacterEditorTempTaggedSkills[--i] != -1) {
            break;
        }
    }

    if (gCharacterEditorIsCreationMode) {
        v3 -= gCharacterEditorIsCreationMode;
    }

    gCharacterEditorTaggedSkillCount = v3;

    traitsGetSelected(&(gCharacterEditorTempTraits[0]), &(gCharacterEditorTempTraits[1]));

    i = 2;
    v3 = 0;
    for (v3 = 0; v3 < 2; v3++) {
        if (gCharacterEditorTempTraits[v3] != -1) {
            break;
        }
    }

    gCharacterEditorTempTraitCount = v3;

    critterUpdateDerivedStats(gDude);

    cur_hp = critterGetHitPoints(gDude);
    critterAdjustHitPoints(gDude, gCharacterEditorHitPointsBackup - cur_hp);
}

// 0x43A9CC
static char* _itostndn(int value, char* dest)
{
    int v16[7];
    memcpy(v16, dword_431DD4, sizeof(v16));

    char* savedDest = dest;

    if (value != 0) {
        *dest = '\0';

        bool v3 = false;
        for (int index = 0; index < 7; index++) {
            int v18 = value / v16[index];
            if (v18 > 0 || v3) {
                char temp[64]; // TODO: Size is probably wrong.
                compat_itoa(v18, temp, 10);
                strcat(dest, temp);

                v3 = true;

                value -= v16[index] * v18;

                if (index == 0 || index == 3) {
                    strcat(dest, ",");
                }
            }
        }
    } else {
        strcpy(dest, "0");
    }

    return savedDest;
}

// 0x43AAEC
static int characterEditorDrawCardWithOptions(int graphicId, const char* name, const char* attributes, char* description)
{
    FrmImage frmImage;
    int fid = buildFid(OBJ_TYPE_SKILLDEX, graphicId, 0, 0, 0);
    if (!frmImage.lock(fid)) {
        return -1;
    }

    blitBufferToBuffer(frmImage.getData(),
        frmImage.getWidth(),
        frmImage.getHeight(),
        frmImage.getWidth(),
        gCharacterEditorWindowBuffer + 640 * 309 + 484,
        640);

    int extraDescriptionWidth = 150;
    unsigned char* data = frmImage.getData();
    for (int y = 0; y < frmImage.getHeight(); y++) {
        for (int x = 0; x < frmImage.getWidth(); x++) {
            if (HighRGB(*data) < 2) {
                extraDescriptionWidth = std::min(extraDescriptionWidth, x);
            }
            data++;
        }
    }

    extraDescriptionWidth -= 8;
    if (extraDescriptionWidth < 0) {
        extraDescriptionWidth = 0;
    }

    fontSetCurrent(102);

    fontDrawText(gCharacterEditorWindowBuffer + 640 * 272 + 348, name, 640, 640, _colorTable[0]);
    int nameFontLineHeight = fontGetLineHeight();
    if (attributes != nullptr) {
        int nameWidth = fontGetStringWidth(name);

        fontSetCurrent(101);
        int attributesFontLineHeight = fontGetLineHeight();
        fontDrawText(gCharacterEditorWindowBuffer + 640 * (268 + nameFontLineHeight - attributesFontLineHeight) + 348 + nameWidth + 8, attributes, 640, 640, _colorTable[0]);
    }

    windowDrawLine(gCharacterEditorWindow, 348, nameFontLineHeight + 272, 613, nameFontLineHeight + 272, _colorTable[0]);
    windowDrawLine(gCharacterEditorWindow, 348, nameFontLineHeight + 273, 613, nameFontLineHeight + 273, _colorTable[0]);

    fontSetCurrent(101);

    int descriptionFontLineHeight = fontGetLineHeight();

    short beginnings[WORD_WRAP_MAX_COUNT];
    short beginningsCount;
    if (wordWrap(description, extraDescriptionWidth + 136, beginnings, &beginningsCount) != 0) {
        // TODO: Leaking graphic handle.
        return -1;
    }

    int y = 315;
    for (short i = 0; i < beginningsCount - 1; i++) {
        short beginning = beginnings[i];
        short ending = beginnings[i + 1];
        char c = description[ending];
        description[ending] = '\0';
        fontDrawText(gCharacterEditorWindowBuffer + 640 * y + 348, description + beginning, 640, 640, _colorTable[0]);
        description[ending] = c;
        y += descriptionFontLineHeight;
    }

    if (graphicId != gCharacterEditorCardFrmId || strcmp(name, gCharacterEditorCardTitle) != 0) {
        if (gCharacterEditorCardDrawn) {
            soundPlayFile("isdxxxx1");
        }
    }

    strcpy(gCharacterEditorCardTitle, name);
    gCharacterEditorCardFrmId = graphicId;
    gCharacterEditorCardDrawn = true;

    return 0;
}

// 0x43AE8
static void characterEditorHandleFolderButtonPressed()
{
    mouseGetPositionInWindow(gCharacterEditorWindow, &gCharacterEditorMouseX, &gCharacterEditorMouseY);
    soundPlayFile("ib3p1xx1");

    if (gCharacterEditorMouseX >= 208) {
        characterEditorSelectedItem = 41;
        characterEditorWindowSelectedFolder = EDITOR_FOLDER_KILLS;
    } else if (gCharacterEditorMouseX > 110) {
        characterEditorSelectedItem = 42;
        characterEditorWindowSelectedFolder = EDITOR_FOLDER_KARMA;
    } else {
        characterEditorSelectedItem = 40;
        characterEditorWindowSelectedFolder = EDITOR_FOLDER_PERKS;
    }

    characterEditorDrawFolders();
    characterEditorDrawCard();
}

// 0x43AF40
static void characterEditorHandleInfoButtonPressed(int eventCode)
{
    mouseGetPositionInWindow(gCharacterEditorWindow, &gCharacterEditorMouseX, &gCharacterEditorMouseY);

    switch (eventCode) {
    case 525:
        if (1) {
            // TODO: Original code is slightly different.
            double mouseY = gCharacterEditorMouseY;
            for (int index = 0; index < 7; index++) {
                double buttonTop = gCharacterEditorPrimaryStatY[index];
                double buttonBottom = gCharacterEditorPrimaryStatY[index] + 22;
                double allowance = 5.0 - index * 0.25;
                if (mouseY >= buttonTop - allowance && mouseY <= buttonBottom + allowance) {
                    characterEditorSelectedItem = index;
                    break;
                }
            }
        }
        break;
    case 526:
        if (gCharacterEditorIsCreationMode) {
            characterEditorSelectedItem = 7;
        } else {
            int offset = gCharacterEditorMouseY - 280;
            if (offset < 0) {
                offset = 0;
            }

            characterEditorSelectedItem = offset / 10 + 7;
        }
        break;
    case 527:
        if (!gCharacterEditorIsCreationMode) {
            fontSetCurrent(101);
            int offset = gCharacterEditorMouseY - 364;
            if (offset < 0) {
                offset = 0;
            }
            characterEditorSelectedItem = offset / (fontGetLineHeight() + 1) + 10;
        }
        break;
    case 528:
        if (1) {
            int offset = gCharacterEditorMouseY - 41;
            if (offset < 0) {
                offset = 0;
            }

            characterEditorSelectedItem = offset / 13 + 43;
        }
        break;
    case 529: {
        int offset = gCharacterEditorMouseY - 175;
        if (offset < 0) {
            offset = 0;
        }

        characterEditorSelectedItem = offset / 13 + 51;
        break;
    }
    case 530:
        characterEditorSelectedItem = 80;
        break;
    case 531:
        if (1) {
            int offset = gCharacterEditorMouseY - 27;
            if (offset < 0) {
                offset = 0;
            }

            gCharacterEditorCurrentSkill = (int)(offset * 0.092307694);
            if (gCharacterEditorCurrentSkill >= 18) {
                gCharacterEditorCurrentSkill = 17;
            }

            characterEditorSelectedItem = gCharacterEditorCurrentSkill + 61;
        }
        break;
    case 532:
        characterEditorSelectedItem = 79;
        break;
    case 533:
        characterEditorSelectedItem = 81;
        break;
    case 534:
        if (1) {
            fontSetCurrent(101);

            // TODO: Original code is slightly different.
            double mouseY = gCharacterEditorMouseY;
            double fontLineHeight = fontGetLineHeight();
            double y = 353.0;
            double step = fontGetLineHeight() + 3 + 0.56;
            int index;
            for (index = 0; index < 8; index++) {
                if (mouseY >= y - 4.0 && mouseY <= y + fontLineHeight) {
                    break;
                }
                y += step;
            }

            if (index == 8) {
                index = 7;
            }

            characterEditorSelectedItem = index + 82;
            if (gCharacterEditorMouseX >= 169) {
                characterEditorSelectedItem += 8;
            }
        }
        break;
    }

    characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
    characterEditorDrawOptionalTraits();
    characterEditorDrawSkills(0);
    characterEditorDrawPcStats();
    characterEditorDrawFolders();
    characterEditorDrawDerivedStats();
    characterEditorDrawCard();
}

// 0x43B230
static void characterEditorHandleAdjustSkillButtonPressed(int keyCode)
{
    if (gCharacterEditorIsCreationMode) {
        return;
    }

    int unspentSp = pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS);
    _repFtime = 4;

    bool isUsingKeyboard = false;
    int rc = 0;

    switch (keyCode) {
    case KEY_PLUS:
    case KEY_UPPERCASE_N:
    case KEY_ARROW_RIGHT:
        isUsingKeyboard = true;
        keyCode = 521;
        break;
    case KEY_MINUS:
    case KEY_UPPERCASE_J:
    case KEY_ARROW_LEFT:
        isUsingKeyboard = true;
        keyCode = 523;
        break;
    }

    char title[64];
    char body1[64];
    char body2[64];

    const char* body[] = {
        body1,
        body2,
    };

    int repeatDelay = 0;
    for (;;) {
        sharedFpsLimiter.mark();

        _frame_time = getTicks();
        if (repeatDelay <= dbl_5018F0) {
            repeatDelay++;
        }

        if (repeatDelay == 1 || repeatDelay > dbl_5018F0) {
            if (repeatDelay > dbl_5018F0) {
                _repFtime++;
                if (_repFtime > 24) {
                    _repFtime = 24;
                }
            }

            rc = 1;
            if (keyCode == 521) {
                if (pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS) > 0) {
                    if (skillAdd(gDude, gCharacterEditorCurrentSkill) == -3) {
                        soundPlayFile("iisxxxx1");

                        snprintf(title, sizeof(title), "%s:", skillGetName(gCharacterEditorCurrentSkill));
                        // At maximum level.
                        strcpy(body1, editorMessage(132));
                        // Unable to increment it.
                        strcpy(body2, editorMessage(133));
                        showDialogBox(title, body, 2, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], DIALOG_BOX_LARGE);
                        rc = -1;
                    }
                } else {
                    soundPlayFile("iisxxxx1");

                    // Not enough skill points available.
                    strcpy(title, editorMessage(136));
                    showDialogBox(title, nullptr, 0, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], DIALOG_BOX_LARGE);
                    rc = -1;
                }
            } else if (keyCode == 523) {
                if (skillGetValue(gDude, gCharacterEditorCurrentSkill) <= gCharacterEditorSkillsBackup[gCharacterEditorCurrentSkill]) {
                    rc = 0;
                } else {
                    if (skillSub(gDude, gCharacterEditorCurrentSkill) == -2) {
                        rc = 0;
                    }
                }

                if (rc == 0) {
                    soundPlayFile("iisxxxx1");

                    snprintf(title, sizeof(title), "%s:", skillGetName(gCharacterEditorCurrentSkill));
                    // At minimum level.
                    strcpy(body1, editorMessage(134));
                    // Unable to decrement it.
                    strcpy(body2, editorMessage(135));
                    showDialogBox(title, body, 2, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], DIALOG_BOX_LARGE);
                    rc = -1;
                }
            }

            characterEditorSelectedItem = gCharacterEditorCurrentSkill + 61;
            characterEditorDrawCard();
            characterEditorDrawSkills(1);

            int flags;
            if (rc == 1) {
                flags = ANIMATE;
            } else {
                flags = 0;
            }

            characterEditorDrawBigNumber(522, 228, flags, pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS), unspentSp, gCharacterEditorWindow);

            windowRefresh(gCharacterEditorWindow);
        }

        if (!isUsingKeyboard) {
            unspentSp = pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS);
            if (repeatDelay >= dbl_5018F0) {
                delay_ms(1000 / _repFtime - (getTicks() - _frame_time));
            } else {
                delay_ms(1000 / 24 - (getTicks() - _frame_time));
            }

            int keyCode = inputGetInput();
            if (keyCode != 522 && keyCode != 524 && rc != -1) {
                renderPresent();
                sharedFpsLimiter.throttle();
                continue;
            }
        }
        return;
    }
}

// 0x43B67C
static void characterEditorToggleTaggedSkill(int skill)
{
    int insertionIndex;

    insertionIndex = 0;
    for (int index = 3; index >= 0; index--) {
        if (gCharacterEditorTempTaggedSkills[index] != -1) {
            break;
        }
        insertionIndex++;
    }

    if (gCharacterEditorIsCreationMode) {
        insertionIndex -= 1;
    }

    gCharacterEditorOldTaggedSkillCount = insertionIndex;

    if (skill == gCharacterEditorTempTaggedSkills[0] || skill == gCharacterEditorTempTaggedSkills[1] || skill == gCharacterEditorTempTaggedSkills[2] || skill == gCharacterEditorTempTaggedSkills[3]) {
        if (skill == gCharacterEditorTempTaggedSkills[0]) {
            gCharacterEditorTempTaggedSkills[0] = gCharacterEditorTempTaggedSkills[1];
            gCharacterEditorTempTaggedSkills[1] = gCharacterEditorTempTaggedSkills[2];
            gCharacterEditorTempTaggedSkills[2] = -1;
        } else if (skill == gCharacterEditorTempTaggedSkills[1]) {
            gCharacterEditorTempTaggedSkills[1] = gCharacterEditorTempTaggedSkills[2];
            gCharacterEditorTempTaggedSkills[2] = -1;
        } else {
            gCharacterEditorTempTaggedSkills[2] = -1;
        }
    } else {
        if (!skillIsShown(skill)) {
            return;
        }
        if (gCharacterEditorTaggedSkillCount > 0) {
            insertionIndex = 0;
            for (int index = 0; index < 3; index++) {
                if (gCharacterEditorTempTaggedSkills[index] == -1) {
                    break;
                }
                insertionIndex++;
            }
            gCharacterEditorTempTaggedSkills[insertionIndex] = skill;
        } else {
            soundPlayFile("iisxxxx1");

            char line1[128];
            strcpy(line1, editorMessage(140));

            char line2[128];
            strcpy(line2, editorMessage(141));

            const char* lines[] = { line2 };
            showDialogBox(line1, lines, 1, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);
        }
    }

    insertionIndex = 0;
    for (int index = 3; index >= 0; index--) {
        if (gCharacterEditorTempTaggedSkills[index] != -1) {
            break;
        }
        insertionIndex++;
    }

    if (gCharacterEditorIsCreationMode) {
        insertionIndex -= 1;
    }

    gCharacterEditorTaggedSkillCount = insertionIndex;

    characterEditorSelectedItem = skill + 61;
    characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
    characterEditorDrawDerivedStats();
    characterEditorDrawSkills(2);
    characterEditorDrawCard();
    windowRefresh(gCharacterEditorWindow);
}

// 0x43B8A8
static void characterEditorDrawOptionalTraits()
{
    int v0 = -1;
    int i;
    int color;
    const char* traitName;
    double step;
    double y;

    if (!gCharacterEditorIsCreationMode) {
        return;
    }

    if (characterEditorSelectedItem >= 82 && characterEditorSelectedItem < 98) {
        v0 = characterEditorSelectedItem - 82;
    }

    blitBufferToBuffer(_editorBackgroundFrmImage.getData() + 640 * 353 + 47, 245, 100, 640, gCharacterEditorWindowBuffer + 640 * 353 + 47, 640);

    fontSetCurrent(101);

    traitsSetSelected(gCharacterEditorTempTraits[0], gCharacterEditorTempTraits[1]);

    step = fontGetLineHeight() + 3 + 0.56;
    y = 353;
    for (i = 0; i < 8; i++) {
        if (i == v0) {
            if (i != gCharacterEditorTempTraits[0] && i != gCharacterEditorTempTraits[1]) {
                color = _colorTable[32747];
            } else {
                color = _colorTable[32767];
            }

            gCharacterEditorFolderCardFrmId = traitGetFrmId(i);
            gCharacterEditorFolderCardTitle = traitGetName(i);
            gCharacterEditorFolderCardSubtitle = nullptr;
            gCharacterEditorFolderCardDescription = traitGetDescription(i);
        } else {
            if (i != gCharacterEditorTempTraits[0] && i != gCharacterEditorTempTraits[1]) {
                color = _colorTable[992];
            } else {
                color = _colorTable[21140];
            }
        }

        traitName = traitGetName(i);
        fontDrawText(gCharacterEditorWindowBuffer + 640 * (int)y + 47, traitName, 640, 640, color);
        y += step;
    }

    y = 353;
    for (i = 8; i < 16; i++) {
        if (i == v0) {
            if (i != gCharacterEditorTempTraits[0] && i != gCharacterEditorTempTraits[1]) {
                color = _colorTable[32747];
            } else {
                color = _colorTable[32767];
            }

            gCharacterEditorFolderCardFrmId = traitGetFrmId(i);
            gCharacterEditorFolderCardTitle = traitGetName(i);
            gCharacterEditorFolderCardSubtitle = nullptr;
            gCharacterEditorFolderCardDescription = traitGetDescription(i);
        } else {
            if (i != gCharacterEditorTempTraits[0] && i != gCharacterEditorTempTraits[1]) {
                color = _colorTable[992];
            } else {
                color = _colorTable[21140];
            }
        }

        traitName = traitGetName(i);
        fontDrawText(gCharacterEditorWindowBuffer + 640 * (int)y + 199, traitName, 640, 640, color);
        y += step;
    }
}

// 0x43BB0C
static void characterEditorToggleOptionalTrait(int trait)
{
    if (trait == gCharacterEditorTempTraits[0] || trait == gCharacterEditorTempTraits[1]) {
        if (trait == gCharacterEditorTempTraits[0]) {
            gCharacterEditorTempTraits[0] = gCharacterEditorTempTraits[1];
            gCharacterEditorTempTraits[1] = -1;
        } else {
            gCharacterEditorTempTraits[1] = -1;
        }
    } else {
        if (gCharacterEditorTempTraitCount == 0) {
            soundPlayFile("iisxxxx1");

            char line1[128];
            strcpy(line1, editorMessage(148));

            char line2[128];
            strcpy(line2, editorMessage(149));

            const char* lines = { line2 };
            showDialogBox(line1, &lines, 1, 192, 126, _colorTable[32328], nullptr, _colorTable[32328], 0);
        } else {
            for (int index = 0; index < 2; index++) {
                if (gCharacterEditorTempTraits[index] == -1) {
                    gCharacterEditorTempTraits[index] = trait;
                    break;
                }
            }
        }
    }

    gCharacterEditorTempTraitCount = 0;
    for (int index = 1; index != 0; index--) {
        if (gCharacterEditorTempTraits[index] != -1) {
            break;
        }
        gCharacterEditorTempTraitCount++;
    }

    characterEditorSelectedItem = trait + EDITOR_FIRST_TRAIT;

    characterEditorDrawOptionalTraits();
    characterEditorDrawSkills(0);
    critterUpdateDerivedStats(gDude);
    characterEditorDrawBigNumber(126, 282, 0, gCharacterEditorRemainingCharacterPoints, 0, gCharacterEditorWindow);
    characterEditorDrawPrimaryStat(RENDER_ALL_STATS, false, 0);
    characterEditorDrawDerivedStats();
    characterEditorDrawCard();
    windowRefresh(gCharacterEditorWindow);
}

static bool maineOldMark(int gvar)
{
    switch (gvar) {
    case GVAR_CHILDKILLER_REPUTATION:
    case GVAR_REPUTATION_SLAVER:
    case GVAR_REPUTATION_SLAVE_OWNER:
    case GVAR_ENEMY_ARROYO:
    case GVAR_START_ARROYO_TRIAL:
        return true;
    default:
        return false;
    }
}

// 0x43BCE0
static void characterEditorDrawKarmaFolder()
{
    char* msg;
    char formattedText[256];

    characterEditorFolderViewClear();

    bool hasSelection = false;
    for (int index = 0; index < gKarmaEntriesLength; index++) {
        KarmaEntry* karmaDescription = &(gKarmaEntries[index]);
        if (maineOldMark(karmaDescription->gvar)) {
            continue;
        }
        if (karmaDescription->gvar == GVAR_PLAYER_REPUTATION) {
            int reputation;
            for (reputation = 0; reputation < gGenericReputationEntriesLength; reputation++) {
                GenericReputationEntry* reputationDescription = &(gGenericReputationEntries[reputation]);
                if (gGameGlobalVars[GVAR_PLAYER_REPUTATION] >= reputationDescription->threshold) {
                    break;
                }
            }

            if (reputation != gGenericReputationEntriesLength) {
                GenericReputationEntry* reputationDescription = &(gGenericReputationEntries[reputation]);

                char reputationValue[32];
                compat_itoa(gGameGlobalVars[GVAR_PLAYER_REPUTATION], reputationValue, 10);

                snprintf(formattedText, sizeof(formattedText),
                    "Standing: %s (%s)",
                    reputationValue,
                    editorMessage(reputationDescription->name));

                if (characterEditorFolderViewDrawString(formattedText)) {
                    gCharacterEditorFolderCardFrmId = karmaDescription->art_num;
                    gCharacterEditorFolderCardTitle = const_cast<char*>("Standing");
                    gCharacterEditorFolderCardSubtitle = nullptr;
                    gCharacterEditorFolderCardDescription = editorMessage(karmaDescription->description);
                    hasSelection = true;
                }
            }
        } else {
            if (gGameGlobalVars[karmaDescription->gvar] != 0) {
                msg = editorMessage(karmaDescription->name);
                if (characterEditorFolderViewDrawString(msg)) {
                    gCharacterEditorFolderCardFrmId = karmaDescription->art_num;
                    gCharacterEditorFolderCardTitle = editorMessage(karmaDescription->name);
                    gCharacterEditorFolderCardSubtitle = nullptr;
                    gCharacterEditorFolderCardDescription = editorMessage(karmaDescription->description);
                    hasSelection = true;
                }
            }
        }
    }

    bool hasTownReputationHeading = false;
    // SFALL
    for (int index = 0; index < gCustomTownReputationEntries.size(); index++) {
        const TownReputationEntry* pair = &(gCustomTownReputationEntries[index]);
        if (wmAreaIsKnown(pair->city)) {
            if (!hasTownReputationHeading) {
                msg = editorMessage(4000);
                if (characterEditorFolderViewDrawHeading(msg)) {
                    gCharacterEditorFolderCardFrmId = 48;
                    gCharacterEditorFolderCardTitle = editorMessage(4000);
                    gCharacterEditorFolderCardSubtitle = nullptr;
                    gCharacterEditorFolderCardDescription = editorMessage(4100);
                }
                hasTownReputationHeading = true;
            }

            char cityShortName[40];
            wmGetAreaIdxName(pair->city, cityShortName);

            int townReputation = gGameGlobalVars[pair->gvar];

            int townReputationGraphicId;
            int townReputationBaseMessageId;

            if (townReputation < -30) {
                townReputationGraphicId = 150;
                townReputationBaseMessageId = 2006; // Vilified
            } else if (townReputation < -15) {
                townReputationGraphicId = 153;
                townReputationBaseMessageId = 2005; // Hated
            } else if (townReputation < 0) {
                townReputationGraphicId = 153;
                townReputationBaseMessageId = 2004; // Antipathy
            } else if (townReputation == 0) {
                townReputationGraphicId = 141;
                townReputationBaseMessageId = 2003; // Neutral
            } else if (townReputation < 15) {
                townReputationGraphicId = 137;
                townReputationBaseMessageId = 2002; // Accepted
            } else if (townReputation < 30) {
                townReputationGraphicId = 137;
                townReputationBaseMessageId = 2001; // Liked
            } else {
                townReputationGraphicId = 135;
                townReputationBaseMessageId = 2000; // Idolized
            }

            msg = editorMessage(townReputationBaseMessageId);
            snprintf(formattedText, sizeof(formattedText),
                "%s: %s",
                cityShortName,
                msg);

            if (characterEditorFolderViewDrawString(formattedText)) {
                gCharacterEditorFolderCardFrmId = townReputationGraphicId;
                gCharacterEditorFolderCardTitle = editorMessage(townReputationBaseMessageId);
                gCharacterEditorFolderCardSubtitle = nullptr;
                gCharacterEditorFolderCardDescription = editorMessage(townReputationBaseMessageId + 100);
                hasSelection = 1;
            }
        }
    }

    bool hasAddictionsHeading = false;
    for (int index = 0; index < ADDICTION_REPUTATION_COUNT; index++) {
        if (gGameGlobalVars[gAddictionReputationVars[index]] != 0) {
            if (!hasAddictionsHeading) {
                // Addictions
                msg = editorMessage(4001);
                if (characterEditorFolderViewDrawHeading(msg)) {
                    gCharacterEditorFolderCardFrmId = 53;
                    gCharacterEditorFolderCardTitle = editorMessage(4001);
                    gCharacterEditorFolderCardSubtitle = nullptr;
                    gCharacterEditorFolderCardDescription = editorMessage(4101);
                    hasSelection = 1;
                }
                hasAddictionsHeading = true;
            }

            msg = editorMessage(1004 + index);
            if (characterEditorFolderViewDrawString(msg)) {
                gCharacterEditorFolderCardFrmId = gAddictionReputationFrmIds[index];
                gCharacterEditorFolderCardTitle = editorMessage(1004 + index);
                gCharacterEditorFolderCardSubtitle = nullptr;
                gCharacterEditorFolderCardDescription = editorMessage(1104 + index);
                hasSelection = 1;
            }
        }
    }

    if (!hasSelection) {
        // SFALL: Custom karma folder.
        gCharacterEditorFolderCardFrmId = customKarmaFolderGetFrmId();
        gCharacterEditorFolderCardTitle = editorMessage(125);
        gCharacterEditorFolderCardSubtitle = nullptr;
        gCharacterEditorFolderCardDescription = editorMessage(128);
    }
}

// 0x43C1B0
int characterEditorSave(File* stream)
{
    if (fileWriteInt32(stream, gCharacterEditorLastLevel) == -1)
        return -1;
    if (fileWriteUInt8(stream, gCharacterEditorHasFreePerk) == -1)
        return -1;

    return 0;
}

// 0x43C1E0
int characterEditorLoad(File* stream)
{
    if (fileReadInt32(stream, &gCharacterEditorLastLevel) == -1)
        return -1;
    if (fileReadUInt8(stream, &gCharacterEditorHasFreePerk) == -1)
        return -1;

    return 0;
}

// 0x43C20C
void characterEditorReset()
{
    gCharacterEditorRemainingCharacterPoints = 5;
    gCharacterEditorLastLevel = 1;
}

// level up if needed
//
// 0x43C228
static int characterEditorUpdateLevel()
{
    int level = pcGetStat(PC_STAT_LEVEL);
    if (level != gCharacterEditorLastLevel && level <= PC_LEVEL_MAX) {
        for (int nextLevel = gCharacterEditorLastLevel + 1; nextLevel <= level; nextLevel++) {
            int sp = pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS);
            sp += 5;
            sp += critterGetBaseStatWithTraitModifier(gDude, STAT_INTELLIGENCE) * 2;
            sp += perkGetRank(gDude, PERK_EDUCATED) * 2;
            sp += traitIsSelected(TRAIT_SKILLED) * 5;
            if (traitIsSelected(TRAIT_GIFTED)) {
                sp -= 5;
                if (sp < 0) {
                    sp = 0;
                }
            }
            if (sp > 99) {
                sp = 99;
            }

            pcSetStat(PC_STAT_UNSPENT_SKILL_POINTS, sp);

            int selectedPerksCount = 0;
            for (int perk = 0; perk < PERK_COUNT; perk++) {
                if (perkGetRank(gDude, perk) != 0) {
                    selectedPerksCount += 1;
                    if (selectedPerksCount >= 37) {
                        break;
                    }
                }
            }

            if (selectedPerksCount < 37) {
                int progression = 3;
                if (traitIsSelected(TRAIT_SKILLED)) {
                    progression += 1;
                }

                if (nextLevel % progression == 0) {
                    gCharacterEditorHasFreePerk = 1;
                }
            }
        }
    }

    gCharacterEditorLastLevel = level;

    return 1;
}

// 0x43C398
static void perkDialogRefreshPerks()
{
    blitBufferToBuffer(
        gPerkDialogBackdrop.data() + 280,
        293,
        PERK_WINDOW_HEIGHT,
        PERK_WINDOW_WIDTH,
        gPerkDialogWindowBuffer + 280,
        PERK_WINDOW_WIDTH);

    perkDialogDrawPerks();

    // NOTE: Original code is slightly different, but basically does the same thing.
    int perk = gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].value;
    int perkFrmId = perkGetFrmId(perk);
    char* perkName = perkGetName(perk);
    char* perkDescription = perkGetDescription(perk);
    char* perkRank = nullptr;
    char perkRankBuffer[32];

    int rank = perkGetRank(gDude, perk);
    if (rank != 0) {
        snprintf(perkRankBuffer, sizeof(perkRankBuffer), "(%d)", rank);
        perkRank = perkRankBuffer;
    }

    perkDialogDrawCard(perkFrmId, perkName, perkRank, perkDescription);

    windowRefresh(gPerkDialogWindow);
}

// 0x43C4F0
static int perkDialogShow()
{
    gPerkDialogTopLine = 0;
    gPerkDialogCurrentLine = 0;
    gPerkDialogCardFrmId = -1;
    gPerkDialogCardTitle[0] = '\0';
    gPerkDialogCardDrawn = false;

    const int perkWindowX = (screenGetWidth() - PERK_WINDOW_WIDTH) / 2;
    const int perkWindowY = (screenGetHeight() - PERK_WINDOW_HEIGHT) / 2;
    gPerkDialogWindow = windowCreate(perkWindowX, perkWindowY, PERK_WINDOW_WIDTH, PERK_WINDOW_HEIGHT, 256, WINDOW_MODAL | WINDOW_DONT_MOVE_TOP);
    if (gPerkDialogWindow == -1) {
        debugPrint("\n *** Error running perks dialog window ***\n");
        return -1;
    }

    gPerkDialogWindowBuffer = windowGetBuffer(gPerkDialogWindow);
    bufferFill(gPerkDialogWindowBuffer, PERK_WINDOW_WIDTH, PERK_WINDOW_HEIGHT,
        PERK_WINDOW_WIDTH, _colorTable[5283]);
    mainePaintWindow(gPerkDialogWindowBuffer, PERK_WINDOW_WIDTH, PERK_WINDOW_HEIGHT, true);
    const auto panel = [](int x, int y, int width, int height, int color) {
        auto* pixels = gPerkDialogWindowBuffer + y * PERK_WINDOW_WIDTH + x;
        bufferFill(pixels, width, height, PERK_WINDOW_WIDTH, color);
    };
    panel(43, 41, 200, 131, _colorTable[4227]);
    panel(276, 18, 281, 194, _colorTable[5283]);
    maineWindowTrueColor(gPerkDialogWindow, gPerkDialogWindowBuffer, PERK_WINDOW_WIDTH, PERK_WINDOW_HEIGHT, true);
    std::copy_n(gPerkDialogWindowBuffer, gPerkDialogBackdrop.size(), gPerkDialogBackdrop.data());

    static MaineMenuButtonArt confirmArt;
    static MaineMenuButtonArt backArt;
    if (maineMenuButton(gPerkDialogWindow, {45, 177, 92, 38}, "Choose", 500, confirmArt) == -1
        || maineMenuButton(gPerkDialogWindow, {147, 177, 92, 38}, "Back", 502, backArt) == -1) {
        windowDestroy(gPerkDialogWindow);
        gPerkDialogWindow = -1;
        return -1;
    }

    MaineMenuButtonArt upArt;
    MaineMenuButtonArt downArt;
    maineMenuButton(gPerkDialogWindow, {8, 46, 33, 42}, "Up", KEY_ARROW_UP, upArt);
    maineMenuButton(gPerkDialogWindow, {8, 94, 33, 42}, "Dn", KEY_ARROW_DOWN, downArt);

    buttonCreate(gPerkDialogWindow,
        PERK_WINDOW_LIST_X,
        PERK_WINDOW_LIST_Y,
        PERK_WINDOW_LIST_WIDTH,
        PERK_WINDOW_LIST_HEIGHT,
        -1,
        -1,
        -1,
        501,
        nullptr,
        nullptr,
        nullptr,
        BUTTON_FLAG_TRANSPARENT);

    fontSetCurrent(103);

    const char* msg;

    // PICK A NEW PERK
    msg = editorMessage(152);
    fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 16 + 49, msg, 220, PERK_WINDOW_WIDTH, _colorTable[(30 << 10) | (27 << 5) | 21]);

    int count = perkDialogDrawPerks();
    if (count <= 0) {
        windowDestroy(gPerkDialogWindow);
        gPerkDialogWindow = -1;
        return 0;
    }

    // NOTE: Original code is slightly different, but does the same thing.
    int perk = gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].value;
    int perkFrmId = perkGetFrmId(perk);
    char* perkName = perkGetName(perk);
    char* perkDescription = perkGetDescription(perk);
    char* perkRank = nullptr;
    char perkRankBuffer[32];

    int rank = perkGetRank(gDude, perk);
    if (rank != 0) {
        snprintf(perkRankBuffer, sizeof(perkRankBuffer), "(%d)", rank);
        perkRank = perkRankBuffer;
    }

    perkDialogDrawCard(perkFrmId, perkName, perkRank, perkDescription);
    windowRefresh(gPerkDialogWindow);

    int rc = perkDialogHandleInput(count, perkDialogRefreshPerks);

    if (rc == 1) {
        if (perkAdd(gDude, gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].value) == -1) {
            debugPrint("\n*** Unable to add perk! ***\n");
            rc = 2;
        }
    }

    rc &= 1;

    if (rc != 0) {
        if (perkGetRank(gDude, PERK_TAG) != 0 && gCharacterEditorPerksBackup[PERK_TAG] == 0) {
            if (!perkDialogHandleTagPerk()) {
                perkRemove(gDude, PERK_TAG);
                rc = 0;
            }
        } else if (perkGetRank(gDude, PERK_MUTATE) != 0 && gCharacterEditorPerksBackup[PERK_MUTATE] == 0) {
            if (!perkDialogHandleMutatePerk()) {
                perkRemove(gDude, PERK_MUTATE);
                rc = 0;
            }
        } else if (perkGetRank(gDude, PERK_LIFEGIVER) != gCharacterEditorPerksBackup[PERK_LIFEGIVER]) {
            int maxHp = critterGetBonusStat(gDude, STAT_MAXIMUM_HIT_POINTS);
            critterSetBonusStat(gDude, STAT_MAXIMUM_HIT_POINTS, maxHp + 4);
            critterAdjustHitPoints(gDude, 4);
        } else if (perkGetRank(gDude, PERK_EDUCATED) != gCharacterEditorPerksBackup[PERK_EDUCATED]) {
            int sp = pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS);
            pcSetStat(PC_STAT_UNSPENT_SKILL_POINTS, sp + 2);
        }
    }

    characterEditorDrawSkills(0);
    characterEditorDrawPrimaryStat(RENDER_ALL_STATS, 0, 0);
    characterEditorDrawPcStats();
    characterEditorDrawDerivedStats();
    characterEditorDrawFolders();
    characterEditorDrawCard();
    windowRefresh(gCharacterEditorWindow);


    windowDestroy(gPerkDialogWindow);
    gPerkDialogWindow = -1;

    return rc;
}

// 0x43CACC
static int perkDialogHandleInput(int count, void (*refreshProc)())
{
    fontSetCurrent(101);

    int v3 = count - 11;

    int height = fontGetLineHeight();
    int v16 = height + 2;

    int v7 = 0;

    int rc = 0;
    while (rc == 0) {
        sharedFpsLimiter.mark();

        int keyCode = inputGetInput();
        int v19 = 0;

        convertMouseWheelToArrowKey(&keyCode);

        if (keyCode == 500) {
            rc = 1;
        } else if (keyCode == KEY_RETURN) {
            soundPlayFile("ib1p1xx1");
            rc = 1;
        } else if (keyCode == 501) {
            mouseGetPositionInWindow(gPerkDialogWindow, &gCharacterEditorMouseX, &gCharacterEditorMouseY);
            const int row = (gCharacterEditorMouseY - PERK_WINDOW_LIST_Y) / v16;
            if (row < 0 || row >= std::min(11, count - gPerkDialogTopLine)) continue;
            gPerkDialogCurrentLine = row;
            refreshProc();
        } else if (keyCode == 502 || keyCode == KEY_ESCAPE || _game_user_wants_to_quit != 0) {
            rc = 2;
        } else {
            switch (keyCode) {
            case KEY_ARROW_UP:

                gPerkDialogTopLine--;
                if (gPerkDialogTopLine < 0) {
                    gPerkDialogTopLine = 0;

                    gPerkDialogCurrentLine--;
                    if (gPerkDialogCurrentLine < 0) {
                        gPerkDialogCurrentLine = 0;
                    }
                }

                refreshProc();
                break;
            case KEY_PAGE_UP:

                for (int index = 0; index < 11; index++) {
                    gPerkDialogTopLine--;
                    if (gPerkDialogTopLine < 0) {
                        gPerkDialogTopLine = 0;

                        gPerkDialogCurrentLine--;
                        if (gPerkDialogCurrentLine < 0) {
                            gPerkDialogCurrentLine = 0;
                        }
                    }
                }

                refreshProc();
                break;
            case KEY_ARROW_DOWN:

                if (count > 11) {
                    gPerkDialogTopLine++;
                    if (gPerkDialogTopLine > count - 11) {
                        gPerkDialogTopLine = count - 11;

                        gPerkDialogCurrentLine++;
                        if (gPerkDialogCurrentLine > 10) {
                            gPerkDialogCurrentLine = 10;
                        }
                    }
                } else {
                    gPerkDialogCurrentLine++;
                    if (gPerkDialogCurrentLine > count - 1) {
                        gPerkDialogCurrentLine = count - 1;
                    }
                }

                refreshProc();
                break;
            case KEY_PAGE_DOWN:

                for (int index = 0; index < 11; index++) {
                    if (count > 11) {
                        gPerkDialogTopLine++;
                        if (gPerkDialogTopLine > count - 11) {
                            gPerkDialogTopLine = count - 11;

                            gPerkDialogCurrentLine++;
                            if (gPerkDialogCurrentLine > 10) {
                                gPerkDialogCurrentLine = 10;
                            }
                        }
                    } else {
                        gPerkDialogCurrentLine++;
                        if (gPerkDialogCurrentLine > count - 1) {
                            gPerkDialogCurrentLine = count - 1;
                        }
                    }
                }

                refreshProc();
                break;
            case 572:
                _repFtime = 4;

                do {
                    sharedFpsLimiter.mark();

                    _frame_time = getTicks();
                    if (v19 <= dbl_5019BE) {
                        v19++;
                    }

                    if (v19 == 1 || v19 > dbl_5019BE) {
                        if (v19 > dbl_5019BE) {
                            _repFtime++;
                            if (_repFtime > 24) {
                                _repFtime = 24;
                            }
                        }

                        gPerkDialogTopLine--;
                        if (gPerkDialogTopLine < 0) {
                            gPerkDialogTopLine = 0;

                            gPerkDialogCurrentLine--;
                            if (gPerkDialogCurrentLine < 0) {
                                gPerkDialogCurrentLine = 0;
                            }
                        }
                        refreshProc();
                    }

                    if (v19 < dbl_5019BE) {
                        delay_ms(1000 / 24 - (getTicks() - _frame_time));
                    } else {
                        delay_ms(1000 / _repFtime - (getTicks() - _frame_time));
                    }

                    renderPresent();
                    sharedFpsLimiter.throttle();
                } while (inputGetInput() != 574);

                break;
            case 573:
                _repFtime = 4;

                if (count > 11) {
                    do {
                        sharedFpsLimiter.mark();

                        _frame_time = getTicks();
                        if (v19 <= dbl_5019BE) {
                            v19++;
                        }

                        if (v19 == 1 || v19 > dbl_5019BE) {
                            if (v19 > dbl_5019BE) {
                                _repFtime++;
                                if (_repFtime > 24) {
                                    _repFtime = 24;
                                }
                            }

                            gPerkDialogTopLine++;
                            if (gPerkDialogTopLine > count - 11) {
                                gPerkDialogTopLine = count - 11;

                                gPerkDialogCurrentLine++;
                                if (gPerkDialogCurrentLine > 10) {
                                    gPerkDialogCurrentLine = 10;
                                }
                            }

                            refreshProc();
                        }

                        if (v19 < dbl_5019BE) {
                            delay_ms(1000 / 24 - (getTicks() - _frame_time));
                        } else {
                            delay_ms(1000 / _repFtime - (getTicks() - _frame_time));
                        }

                        renderPresent();
                        sharedFpsLimiter.throttle();
                    } while (inputGetInput() != 575);
                } else {
                    do {
                        sharedFpsLimiter.mark();

                        _frame_time = getTicks();
                        if (v19 <= dbl_5019BE) {
                            v19++;
                        }

                        if (v19 == 1 || v19 > dbl_5019BE) {
                            if (v19 > dbl_5019BE) {
                                _repFtime++;
                                if (_repFtime > 24) {
                                    _repFtime = 24;
                                }
                            }

                            gPerkDialogCurrentLine++;
                            if (gPerkDialogCurrentLine > count - 1) {
                                gPerkDialogCurrentLine = count - 1;
                            }

                            refreshProc();
                        }

                        if (v19 < dbl_5019BE) {
                            delay_ms(1000 / 24 - (getTicks() - _frame_time));
                        } else {
                            delay_ms(1000 / _repFtime - (getTicks() - _frame_time));
                        }

                        renderPresent();
                        sharedFpsLimiter.throttle();
                    } while (inputGetInput() != 575);
                }
                break;
            case KEY_HOME:
                gPerkDialogTopLine = 0;
                gPerkDialogCurrentLine = 0;
                refreshProc();
                break;
            case KEY_END:
                if (count > 11) {
                    gPerkDialogTopLine = count - 11;
                    gPerkDialogCurrentLine = 10;
                } else {
                    gPerkDialogCurrentLine = count - 1;
                }
                refreshProc();
                break;
            default:
                if (getTicksSince(_frame_time) > 700) {
                    _frame_time = getTicks();
                }
                break;
            }
        }

        renderPresent();
        sharedFpsLimiter.throttle();
    }

    return rc;
}

// 0x43D0BC
static int perkDialogDrawPerks()
{
    blitBufferToBuffer(
        gPerkDialogBackdrop.data() + PERK_WINDOW_WIDTH * 43 + 45,
        192,
        129,
        PERK_WINDOW_WIDTH,
        gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 43 + 45,
        PERK_WINDOW_WIDTH);

    fontSetCurrent(101);

    int perks[PERK_COUNT];
    int count = perkGetAvailablePerks(gDude, perks);
    if (count == 0) {
        return 0;
    }

    for (int perk = 0; perk < PERK_COUNT; perk++) {
        gPerkDialogOptionList[perk].value = 0;
        gPerkDialogOptionList[perk].name = nullptr;
    }

    for (int index = 0; index < count; index++) {
        gPerkDialogOptionList[index].value = perks[index];
        gPerkDialogOptionList[index].name = perkGetName(perks[index]);
    }

    qsort(gPerkDialogOptionList, count, sizeof(*gPerkDialogOptionList), perkDialogOptionCompare);

    int v16 = count - gPerkDialogTopLine;
    if (v16 > 11) {
        v16 = 11;
    }

    v16 += gPerkDialogTopLine;

    int y = 43;
    int yStep = fontGetLineHeight() + 2;
    for (int index = gPerkDialogTopLine; index < v16; index++) {
        int color;
        if (index == gPerkDialogTopLine + gPerkDialogCurrentLine) {
            color = _colorTable[32747];
        } else {
            color = _colorTable[(24 << 10) | (22 << 5) | 17];
        }

        fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * y + 45, gPerkDialogOptionList[index].name, PERK_WINDOW_WIDTH, PERK_WINDOW_WIDTH, color);

        if (perkGetRank(gDude, gPerkDialogOptionList[index].value) != 0) {
            char rankString[256];
            snprintf(rankString, sizeof(rankString), "(%d)", perkGetRank(gDude, gPerkDialogOptionList[index].value));
            fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * y + 207, rankString, PERK_WINDOW_WIDTH, PERK_WINDOW_WIDTH, color);
        }

        y += yStep;
    }

    return count;
}

// 0x43D2F8
static void perkDialogRefreshTraits()
{
    blitBufferToBuffer(gPerkDialogBackdrop.data() + 280,
        293,
        PERK_WINDOW_HEIGHT,
        PERK_WINDOW_WIDTH,
        gPerkDialogWindowBuffer + 280,
        PERK_WINDOW_WIDTH);

    perkDialogDrawTraits(gPerkDialogOptionCount);

    char* traitName = gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].name;
    char* tratDescription = traitGetDescription(gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].value);
    int frmId = traitGetFrmId(gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].value);
    perkDialogDrawCard(frmId, traitName, nullptr, tratDescription);

    windowRefresh(gPerkDialogWindow);
}

// 0x43D38C
static bool perkDialogHandleMutatePerk()
{
    gPerkDialogCardFrmId = -1;
    gPerkDialogCardTitle[0] = '\0';
    gPerkDialogCardDrawn = false;

    int traitCount = TRAITS_MAX_SELECTED_COUNT - 1;
    int traitIndex = 0;
    while (traitCount >= 0) {
        if (gCharacterEditorTempTraits[traitIndex] != -1) {
            break;
        }
        traitCount--;
        traitIndex++;
    }

    gCharacterEditorTempTraitCount = TRAITS_MAX_SELECTED_COUNT - traitIndex;

    bool result = true;
    if (gCharacterEditorTempTraitCount >= 1) {
        fontSetCurrent(103);

        blitBufferToBuffer(gPerkDialogBackdrop.data() + PERK_WINDOW_WIDTH * 14 + 49,
            206,
            fontGetLineHeight() + 2,
            PERK_WINDOW_WIDTH,
            gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 15 + 49,
            PERK_WINDOW_WIDTH);

        // LOSE A TRAIT
        char* msg = editorMessage(154);
        fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 16 + 49, msg, PERK_WINDOW_WIDTH, PERK_WINDOW_WIDTH, _colorTable[(30 << 10) | (27 << 5) | 21]);

        gPerkDialogOptionCount = 0;
        gPerkDialogCurrentLine = 0;
        gPerkDialogTopLine = 0;
        perkDialogRefreshTraits();

        int rc = perkDialogHandleInput(gCharacterEditorTempTraitCount, perkDialogRefreshTraits);
        if (rc == 1) {
            if (gPerkDialogCurrentLine == 0) {
                if (gCharacterEditorTempTraitCount == 1) {
                    gCharacterEditorTempTraits[0] = -1;
                    gCharacterEditorTempTraits[1] = -1;
                } else {
                    if (gPerkDialogOptionList[0].value == gCharacterEditorTempTraits[0]) {
                        gCharacterEditorTempTraits[0] = gCharacterEditorTempTraits[1];
                        gCharacterEditorTempTraits[1] = -1;
                    } else {
                        gCharacterEditorTempTraits[1] = -1;
                    }
                }
            } else {
                if (gPerkDialogOptionList[0].value == gCharacterEditorTempTraits[0]) {
                    gCharacterEditorTempTraits[1] = -1;
                } else {
                    gCharacterEditorTempTraits[0] = gCharacterEditorTempTraits[1];
                    gCharacterEditorTempTraits[1] = -1;
                }
            }
        } else {
            result = false;
        }
    }

    if (result) {
        fontSetCurrent(103);

        blitBufferToBuffer(gPerkDialogBackdrop.data() + PERK_WINDOW_WIDTH * 14 + 49,
            206,
            fontGetLineHeight() + 2,
            PERK_WINDOW_WIDTH,
            gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 15 + 49,
            PERK_WINDOW_WIDTH);

        // PICK A NEW TRAIT
        char* msg = editorMessage(153);
        fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 16 + 49, msg, PERK_WINDOW_WIDTH, PERK_WINDOW_WIDTH, _colorTable[(30 << 10) | (27 << 5) | 21]);

        gPerkDialogCurrentLine = 0;
        gPerkDialogTopLine = 0;
        gPerkDialogOptionCount = 1;

        perkDialogRefreshTraits();

        int count = 16 - gCharacterEditorTempTraitCount;
        if (count > 16) {
            count = 16;
        }

        int rc = perkDialogHandleInput(count, perkDialogRefreshTraits);
        if (rc == 1) {
            if (gCharacterEditorTempTraitCount != 0) {
                gCharacterEditorTempTraits[1] = gPerkDialogOptionList[gPerkDialogCurrentLine + gPerkDialogTopLine].value;
            } else {
                gCharacterEditorTempTraits[0] = gPerkDialogOptionList[gPerkDialogCurrentLine + gPerkDialogTopLine].value;
                gCharacterEditorTempTraits[1] = -1;
            }

            traitsSetSelected(gCharacterEditorTempTraits[0], gCharacterEditorTempTraits[1]);
        } else {
            result = false;
        }
    }

    if (!result) {
        memcpy(gCharacterEditorTempTraits, gCharacterEditorOptionalTraitsBackup, sizeof(gCharacterEditorTempTraits));
    }

    return result;
}

// 0x43D668
static void perkDialogRefreshSkills()
{
    blitBufferToBuffer(gPerkDialogBackdrop.data() + 280,
        293,
        PERK_WINDOW_HEIGHT,
        PERK_WINDOW_WIDTH,
        gPerkDialogWindowBuffer + 280,
        PERK_WINDOW_WIDTH);

    perkDialogDrawSkills();

    char* name = gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].name;
    char* description = skillGetDescription(gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].value);
    int frmId = skillGetFrmId(gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].value);
    perkDialogDrawCard(frmId, name, nullptr, description);

    windowRefresh(gPerkDialogWindow);
}

// 0x43D6F8
static bool perkDialogHandleTagPerk()
{
    fontSetCurrent(103);

    blitBufferToBuffer(gPerkDialogBackdrop.data() + 573 * 14 + 49,
        206,
        fontGetLineHeight() + 2,
        573,
        gPerkDialogWindowBuffer + 573 * 15 + 49,
        573);

    // PICK A NEW TAG SKILL
    char* messageListItemText = editorMessage(155);
    fontDrawText(gPerkDialogWindowBuffer + 573 * 16 + 49, messageListItemText, 573, 573, _colorTable[(30 << 10) | (27 << 5) | 21]);

    gPerkDialogCurrentLine = 0;
    gPerkDialogTopLine = 0;
    gPerkDialogCardFrmId = -1;
    gPerkDialogCardTitle[0] = '\0';
    gPerkDialogCardDrawn = false;
    perkDialogRefreshSkills();

    int rc = perkDialogHandleInput(gPerkDialogOptionCount, perkDialogRefreshSkills);
    if (rc != 1) {
        memcpy(gCharacterEditorTempTaggedSkills, gCharacterEditorTaggedSkillsBackup, sizeof(gCharacterEditorTempTaggedSkills));
        skillsSetTagged(gCharacterEditorTaggedSkillsBackup, NUM_TAGGED_SKILLS);
        return false;
    }

    gCharacterEditorTempTaggedSkills[3] = gPerkDialogOptionList[gPerkDialogTopLine + gPerkDialogCurrentLine].value;
    skillsSetTagged(gCharacterEditorTempTaggedSkills, NUM_TAGGED_SKILLS);

    return true;
}

// 0x43D81C
static void perkDialogDrawSkills()
{
    blitBufferToBuffer(gPerkDialogBackdrop.data() + PERK_WINDOW_WIDTH * 43 + 45,
        192,
        129,
        PERK_WINDOW_WIDTH,
        gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 43 + 45,
        PERK_WINDOW_WIDTH);

    fontSetCurrent(101);

    gPerkDialogOptionCount = 0;

    int y = 43;
    int yStep = fontGetLineHeight() + 2;

    for (int skill = 0; skill < SKILL_COUNT; skill++) {
        if (skill != gCharacterEditorTempTaggedSkills[0] && skill != gCharacterEditorTempTaggedSkills[1] && skill != gCharacterEditorTempTaggedSkills[2] && skill != gCharacterEditorTempTaggedSkills[3]) {
            gPerkDialogOptionList[gPerkDialogOptionCount].value = skill;
            gPerkDialogOptionList[gPerkDialogOptionCount].name = skillGetName(skill);
            gPerkDialogOptionCount++;
        }
    }

    qsort(gPerkDialogOptionList, gPerkDialogOptionCount, sizeof(*gPerkDialogOptionList), perkDialogOptionCompare);

    for (int index = gPerkDialogTopLine; index < gPerkDialogTopLine + 11; index++) {
        int color;
        if (index == gPerkDialogCurrentLine + gPerkDialogTopLine) {
            color = _colorTable[32747];
        } else {
            color = _colorTable[(24 << 10) | (22 << 5) | 17];
        }

        fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * y + 45, gPerkDialogOptionList[index].name, PERK_WINDOW_WIDTH, PERK_WINDOW_WIDTH, color);
        y += yStep;
    }
}

// 0x43D960
static int perkDialogDrawTraits(int a1)
{
    blitBufferToBuffer(gPerkDialogBackdrop.data() + PERK_WINDOW_WIDTH * 43 + 45,
        192,
        129,
        PERK_WINDOW_WIDTH,
        gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 43 + 45,
        PERK_WINDOW_WIDTH);

    fontSetCurrent(101);

    int y = 43;
    int yStep = fontGetLineHeight() + 2;

    if (a1 != 0) {
        int count = 0;
        for (int trait = 0; trait < TRAIT_COUNT; trait++) {
            if (trait != gCharacterEditorOptionalTraitsBackup[0] && trait != gCharacterEditorOptionalTraitsBackup[1]) {
                gPerkDialogOptionList[count].value = trait;
                gPerkDialogOptionList[count].name = traitGetName(trait);
                count++;
            }
        }

        qsort(gPerkDialogOptionList, count, sizeof(*gPerkDialogOptionList), perkDialogOptionCompare);

        for (int index = gPerkDialogTopLine; index < gPerkDialogTopLine + 11; index++) {
            int color;
            if (index == gPerkDialogCurrentLine + gPerkDialogTopLine) {
                color = _colorTable[32747];
            } else {
                color = _colorTable[(24 << 10) | (22 << 5) | 17];
            }

            fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * y + 45, gPerkDialogOptionList[index].name, PERK_WINDOW_WIDTH, PERK_WINDOW_WIDTH, color);
            y += yStep;
        }
    } else {
        // NOTE: Original code does not use loop.
        for (int index = 0; index < TRAITS_MAX_SELECTED_COUNT; index++) {
            gPerkDialogOptionList[index].value = gCharacterEditorTempTraits[index];
            gPerkDialogOptionList[index].name = traitGetName(gCharacterEditorTempTraits[index]);
        }

        if (gCharacterEditorTempTraitCount > 1) {
            qsort(gPerkDialogOptionList, gCharacterEditorTempTraitCount, sizeof(*gPerkDialogOptionList), perkDialogOptionCompare);
        }

        for (int index = 0; index < gCharacterEditorTempTraitCount; index++) {
            int color;
            if (index == gPerkDialogCurrentLine) {
                color = _colorTable[32747];
            } else {
                color = _colorTable[(24 << 10) | (22 << 5) | 17];
            }

            fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * y + 45, gPerkDialogOptionList[index].name, PERK_WINDOW_WIDTH, PERK_WINDOW_WIDTH, color);
            y += yStep;
        }
    }
    return 0;
}

// 0x43DB48
static int perkDialogOptionCompare(const void* a1, const void* a2)
{
    PerkDialogOption* v1 = (PerkDialogOption*)a1;
    PerkDialogOption* v2 = (PerkDialogOption*)a2;
    return strcmp(v1->name, v2->name);
}

// 0x43DB54
static int perkDialogDrawCard(int frmId, const char* name, const char* rank, char* description)
{
    const int headingColor = _colorTable[(30 << 10) | (27 << 5) | 21];
    const int bodyColor = _colorTable[(24 << 10) | (22 << 5) | 17];
    fontSetCurrent(103);
    fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 29 + 290,
        name, 250, PERK_WINDOW_WIDTH, headingColor);
    fontSetCurrent(101);
    if (rank != nullptr) {
        fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * 49 + 290,
            rank, 250, PERK_WINDOW_WIDTH, bodyColor);
    }
    windowDrawLine(gPerkDialogWindow, 290, 63, 543, 63, bodyColor);

    int y = 74;
    short beginnings[WORD_WRAP_MAX_COUNT];
    short count;
    if (description != nullptr && wordWrap(description, 250, beginnings, &count) == 0) {
        const int step = fontGetLineHeight() + 3;
        for (int i = 1; i < count && y + step <= 209; ++i) {
            const std::string line(description + beginnings[i - 1], beginnings[i] - beginnings[i - 1]);
            fontDrawText(gPerkDialogWindowBuffer + PERK_WINDOW_WIDTH * y + 290,
                line.c_str(), 250, PERK_WINDOW_WIDTH, bodyColor);
            y += step;
        }
    }

    if (frmId != gPerkDialogCardFrmId || strcmp(gPerkDialogCardTitle, name) != 0) {
        if (gPerkDialogCardDrawn) {
            soundPlayFile("isdxxxx1");
        }
    }

    strcpy(gPerkDialogCardTitle, name);
    gPerkDialogCardFrmId = frmId;
    gPerkDialogCardDrawn = true;

    return 0;
}

// copy editor perks to character
//
// 0x43DEBC
static void _pop_perks()
{
    for (int perk = 0; perk < PERK_COUNT; perk++) {
        for (;;) {
            int rank = perkGetRank(gDude, perk);
            if (rank <= gCharacterEditorPerksBackup[perk]) {
                break;
            }

            perkRemove(gDude, perk);
        }
    }

    for (int i = 0; i < PERK_COUNT; i++) {
        for (;;) {
            int rank = perkGetRank(gDude, i);
            if (rank >= gCharacterEditorPerksBackup[i]) {
                break;
            }

            perkAdd(gDude, i);
        }
    }
}

// validate SPECIAL stats are <= 10
//
// 0x43DF50
static int _is_supper_bonus()
{
    for (int stat = 0; stat < 7; stat++) {
        int v1 = critterGetBaseStatWithTraitModifier(gDude, stat);
        int v2 = critterGetBonusStat(gDude, stat);
        if (v1 + v2 > 10) {
            return 1;
        }
    }

    return 0;
}

// 0x43DF8C
static int characterEditorFolderViewInit()
{
    gCharacterEditorKarmaFolderTopLine = 0;
    gCharacterEditorPerkFolderTopLine = 0;
    gCharacterEditorKillsFolderTopLine = 0;

    if (gCharacterEditorFolderViewScrollUpBtn == -1) {
        gCharacterEditorFolderViewScrollUpBtn = buttonCreate(gCharacterEditorWindow, 317, 364, _editorFrmImages[22].getWidth(), _editorFrmImages[22].getHeight(), -1, -1, -1, 17000, _editorFrmImages[21].getData(), _editorFrmImages[22].getData(), nullptr, 32);
        if (gCharacterEditorFolderViewScrollUpBtn == -1) {
            return -1;
        }

        buttonSetCallbacks(gCharacterEditorFolderViewScrollUpBtn, _gsound_red_butt_press, nullptr);
    }

    if (gCharacterEditorFolderViewScrollDownBtn == -1) {
        gCharacterEditorFolderViewScrollDownBtn = buttonCreate(gCharacterEditorWindow,
            317,
            365 + _editorFrmImages[22].getHeight(),
            _editorFrmImages[4].getWidth(),
            _editorFrmImages[4].getHeight(),
            gCharacterEditorFolderViewScrollDownBtn,
            gCharacterEditorFolderViewScrollDownBtn,
            gCharacterEditorFolderViewScrollDownBtn,
            17001,
            _editorFrmImages[3].getData(),
            _editorFrmImages[4].getData(),
            nullptr,
            32);
        if (gCharacterEditorFolderViewScrollDownBtn == -1) {
            buttonDestroy(gCharacterEditorFolderViewScrollUpBtn);
            return -1;
        }

        buttonSetCallbacks(gCharacterEditorFolderViewScrollDownBtn, _gsound_red_butt_press, nullptr);
    }

    return 0;
}

// 0x43E0D4
static void characterEditorFolderViewScroll(int direction)
{
    int* v1;

    switch (characterEditorWindowSelectedFolder) {
    case EDITOR_FOLDER_PERKS:
        v1 = &gCharacterEditorPerkFolderTopLine;
        break;
    case EDITOR_FOLDER_KARMA:
        v1 = &gCharacterEditorKarmaFolderTopLine;
        break;
    case EDITOR_FOLDER_KILLS:
        v1 = &gCharacterEditorKillsFolderTopLine;
        break;
    default:
        return;
    }

    if (direction >= 0) {
        if (gCharacterEditorFolderViewMaxLines + gCharacterEditorFolderViewTopLine <= gCharacterEditorFolderViewCurrentLine) {
            gCharacterEditorFolderViewTopLine++;
            if (characterEditorSelectedItem >= 10 && characterEditorSelectedItem < 43 && characterEditorSelectedItem != 10) {
                characterEditorSelectedItem--;
            }
        }
    } else {
        if (gCharacterEditorFolderViewTopLine > 0) {
            gCharacterEditorFolderViewTopLine--;
            if (characterEditorSelectedItem >= 10 && characterEditorSelectedItem < 43 && gCharacterEditorFolderViewMaxLines + 9 > characterEditorSelectedItem) {
                characterEditorSelectedItem++;
            }
        }
    }

    *v1 = gCharacterEditorFolderViewTopLine;
    characterEditorDrawFolders();

    if (characterEditorSelectedItem >= 10 && characterEditorSelectedItem < 43) {
        blitBufferToBuffer(
            _editorBackgroundFrmImage.getData() + 640 * 267 + 345,
            277,
            170,
            640,
            gCharacterEditorWindowBuffer + 640 * 267 + 345,
            640);
        characterEditorDrawCardWithOptions(gCharacterEditorFolderCardFrmId, gCharacterEditorFolderCardTitle, gCharacterEditorFolderCardSubtitle, gCharacterEditorFolderCardDescription);
    }
}

// 0x43E200
static void characterEditorFolderViewClear()
{
    int v0;

    gCharacterEditorFolderViewCurrentLine = 0;
    gCharacterEditorFolderViewNextY = 364;

    v0 = fontGetLineHeight();

    gCharacterEditorFolderViewMaxLines = 9;
    gCharacterEditorFolderViewOffsetY = v0 + 1;

    if (characterEditorSelectedItem < 10 || characterEditorSelectedItem >= 43)
        gCharacterEditorFolderViewHighlightedLine = -1;
    else
        gCharacterEditorFolderViewHighlightedLine = characterEditorSelectedItem - 10;

    if (characterEditorWindowSelectedFolder < 1) {
        if (characterEditorWindowSelectedFolder)
            return;

        gCharacterEditorFolderViewTopLine = gCharacterEditorPerkFolderTopLine;
    } else if (characterEditorWindowSelectedFolder == 1) {
        gCharacterEditorFolderViewTopLine = gCharacterEditorKarmaFolderTopLine;
    } else if (characterEditorWindowSelectedFolder == 2) {
        gCharacterEditorFolderViewTopLine = gCharacterEditorKillsFolderTopLine;
    }
}

// render heading string with line
//
// 0x43E28C
static int characterEditorFolderViewDrawHeading(const char* string)
{
    int lineHeight;
    int x;
    int y;
    int lineLen;
    int gap;
    int v8 = 0;

    if (gCharacterEditorFolderViewMaxLines + gCharacterEditorFolderViewTopLine > gCharacterEditorFolderViewCurrentLine) {
        if (gCharacterEditorFolderViewCurrentLine >= gCharacterEditorFolderViewTopLine) {
            if (gCharacterEditorFolderViewCurrentLine - gCharacterEditorFolderViewTopLine == gCharacterEditorFolderViewHighlightedLine) {
                v8 = 1;
            }
            lineHeight = fontGetLineHeight();
            x = 280;
            y = gCharacterEditorFolderViewNextY + lineHeight / 2;
            if (string != nullptr) {
                gap = fontGetLetterSpacing();
                // TODO: Not sure about this.
                lineLen = fontGetStringWidth(string) + gap * 4;
                x = (x - lineLen) / 2;
                fontDrawText(gCharacterEditorWindowBuffer + 640 * gCharacterEditorFolderViewNextY + 34 + x + gap * 2, string, 640, 640, _colorTable[992]);
                windowDrawLine(gCharacterEditorWindow, 34 + x + lineLen, y, 34 + 280, y, _colorTable[992]);
            }
            windowDrawLine(gCharacterEditorWindow, 34, y, 34 + x, y, _colorTable[992]);
            gCharacterEditorFolderViewNextY += gCharacterEditorFolderViewOffsetY;
        }
        gCharacterEditorFolderViewCurrentLine++;
        return v8;
    } else {
        return 0;
    }
}

// 0x43E3D8
static bool characterEditorFolderViewDrawString(const char* string)
{
    bool success = false;
    int color;

    if (gCharacterEditorFolderViewMaxLines + gCharacterEditorFolderViewTopLine > gCharacterEditorFolderViewCurrentLine) {
        if (gCharacterEditorFolderViewCurrentLine >= gCharacterEditorFolderViewTopLine) {
            if (gCharacterEditorFolderViewCurrentLine - gCharacterEditorFolderViewTopLine == gCharacterEditorFolderViewHighlightedLine) {
                success = true;
                color = _colorTable[32747];
            } else {
                color = _colorTable[992];
            }

            fontDrawText(gCharacterEditorWindowBuffer + 640 * gCharacterEditorFolderViewNextY + 34, string, 640, 640, color);
            gCharacterEditorFolderViewNextY += gCharacterEditorFolderViewOffsetY;
        }

        gCharacterEditorFolderViewCurrentLine++;
    }

    return success;
}

// 0x43E470
static bool characterEditorFolderViewDrawKillsEntry(const char* name, int kills)
{
    char killsString[8];
    int color;
    int gap;

    bool success = false;
    if (gCharacterEditorFolderViewMaxLines + gCharacterEditorFolderViewTopLine > gCharacterEditorFolderViewCurrentLine) {
        if (gCharacterEditorFolderViewCurrentLine >= gCharacterEditorFolderViewTopLine) {
            if (gCharacterEditorFolderViewCurrentLine - gCharacterEditorFolderViewTopLine == gCharacterEditorFolderViewHighlightedLine) {
                color = _colorTable[32747];
                success = true;
            } else {
                color = _colorTable[992];
            }

            compat_itoa(kills, killsString, 10);
            int v6 = fontGetStringWidth(killsString);

            // TODO: Check.
            gap = fontGetLetterSpacing();
            int v11 = gCharacterEditorFolderViewNextY + fontGetLineHeight() / 2;

            fontDrawText(gCharacterEditorWindowBuffer + 640 * gCharacterEditorFolderViewNextY + 34, name, 640, 640, color);

            int v12 = fontGetStringWidth(name);
            windowDrawLine(gCharacterEditorWindow, 34 + v12 + gap, v11, 314 - v6 - gap, v11, color);

            fontDrawText(gCharacterEditorWindowBuffer + 640 * gCharacterEditorFolderViewNextY + 314 - v6, killsString, 640, 640, color);
            gCharacterEditorFolderViewNextY += gCharacterEditorFolderViewOffsetY;
        }

        gCharacterEditorFolderViewCurrentLine++;
    }

    return success;
}

// 0x43E5C4
static int karmaInit()
{
    const char* delim = " \t,";

    if (gKarmaEntries != nullptr) {
        internal_free(gKarmaEntries);
        gKarmaEntries = nullptr;
    }

    gKarmaEntriesLength = 0;

    File* stream = fileOpen("data\\karmavar.txt", "rt");
    if (stream == nullptr) {
        return -1;
    }

    char string[256];
    while (fileReadString(string, 256, stream)) {
        KarmaEntry entry;

        char* pch = string;
        while (isspace(*pch & 0xFF)) {
            pch++;
        }

        if (*pch == '#') {
            continue;
        }

        char* tok = strtok(pch, delim);
        if (tok == nullptr) {
            continue;
        }

        entry.gvar = atoi(tok);

        tok = strtok(nullptr, delim);
        if (tok == nullptr) {
            continue;
        }

        entry.art_num = atoi(tok);

        tok = strtok(nullptr, delim);
        if (tok == nullptr) {
            continue;
        }

        entry.name = atoi(tok);

        tok = strtok(nullptr, delim);
        if (tok == nullptr) {
            continue;
        }

        entry.description = atoi(tok);

        KarmaEntry* entries = (KarmaEntry*)internal_realloc(gKarmaEntries, sizeof(*entries) * (gKarmaEntriesLength + 1));
        if (entries == nullptr) {
            fileClose(stream);

            return -1;
        }

        memcpy(&(entries[gKarmaEntriesLength]), &entry, sizeof(entry));

        gKarmaEntries = entries;
        gKarmaEntriesLength++;
    }

    qsort(gKarmaEntries, gKarmaEntriesLength, sizeof(*gKarmaEntries), karmaEntryCompare);

    fileClose(stream);

    return 0;
}

// NOTE: Inlined.
//
// 0x43E764
static void karmaFree()
{
    if (gKarmaEntries != nullptr) {
        internal_free(gKarmaEntries);
        gKarmaEntries = nullptr;
    }

    gKarmaEntriesLength = 0;
}

// 0x43E78C
static int karmaEntryCompare(const void* a1, const void* a2)
{
    KarmaEntry* v1 = (KarmaEntry*)a1;
    KarmaEntry* v2 = (KarmaEntry*)a2;
    return v1->gvar - v2->gvar;
}

// 0x43E798
static int genericReputationInit()
{
    const char* delim = " \t,";

    if (gGenericReputationEntries != nullptr) {
        internal_free(gGenericReputationEntries);
        gGenericReputationEntries = nullptr;
    }

    gGenericReputationEntriesLength = 0;

    File* stream = fileOpen("data\\genrep.txt", "rt");
    if (stream == nullptr) {
        return -1;
    }

    char string[256];
    while (fileReadString(string, 256, stream)) {
        GenericReputationEntry entry;

        char* pch = string;
        while (isspace(*pch & 0xFF)) {
            pch++;
        }

        if (*pch == '#') {
            continue;
        }

        char* tok = strtok(pch, delim);
        if (tok == nullptr) {
            continue;
        }

        entry.threshold = atoi(tok);

        tok = strtok(nullptr, delim);
        if (tok == nullptr) {
            continue;
        }

        entry.name = atoi(tok);

        GenericReputationEntry* entries = (GenericReputationEntry*)internal_realloc(gGenericReputationEntries, sizeof(*entries) * (gGenericReputationEntriesLength + 1));
        if (entries == nullptr) {
            fileClose(stream);

            return -1;
        }

        memcpy(&(entries[gGenericReputationEntriesLength]), &entry, sizeof(entry));

        gGenericReputationEntries = entries;
        gGenericReputationEntriesLength++;
    }

    qsort(gGenericReputationEntries, gGenericReputationEntriesLength, sizeof(*gGenericReputationEntries), genericReputationCompare);

    fileClose(stream);

    return 0;
}

// NOTE: Inlined.
//
// 0x43E914
static void genericReputationFree()
{
    if (gGenericReputationEntries != nullptr) {
        internal_free(gGenericReputationEntries);
        gGenericReputationEntries = nullptr;
    }

    gGenericReputationEntriesLength = 0;
}

// 0x43E93C
static int genericReputationCompare(const void* a1, const void* a2)
{
    GenericReputationEntry* v1 = (GenericReputationEntry*)a1;
    GenericReputationEntry* v2 = (GenericReputationEntry*)a2;

    if (v2->threshold > v1->threshold) {
        return 1;
    } else if (v2->threshold < v1->threshold) {
        return -1;
    }
    return 0;
}

static void customKarmaFolderInit()
{
    char* karmaFrms = nullptr;
    configGetString(&gSfallConfig, SFALL_CONFIG_MISC_KEY, SFALL_CONFIG_KARMA_FRMS_KEY, &karmaFrms);
    if (karmaFrms != nullptr && karmaFrms[0] == '\0') {
        karmaFrms = nullptr;
    }

    if (karmaFrms == nullptr) {
        return;
    }

    char* karmaPoints = nullptr;
    configGetString(&gSfallConfig, SFALL_CONFIG_MISC_KEY, SFALL_CONFIG_KARMA_POINTS_KEY, &karmaPoints);
    if (karmaPoints != nullptr && karmaPoints[0] == '\0') {
        karmaPoints = nullptr;
    }

    if (karmaPoints == nullptr) {
        return;
    }

    int karmaFrmsCount = 0;
    for (char* pch = karmaFrms; pch != nullptr; pch = strchr(pch + 1, ',')) {
        karmaFrmsCount++;
    }

    int karmaPointsCount = 0;
    for (char* pch = karmaPoints; pch != nullptr; pch = strchr(pch + 1, ',')) {
        karmaPointsCount++;
    }

    gCustomKarmaFolderDescriptions.resize(karmaFrmsCount);

    for (int index = 0; index < karmaFrmsCount; index++) {
        char* pch;

        pch = strchr(karmaFrms, ',');
        if (pch != nullptr) {
            *pch = '\0';
        }

        gCustomKarmaFolderDescriptions[index].frmId = atoi(karmaFrms);

        if (pch != nullptr) {
            *pch = ',';
        }

        karmaFrms = pch + 1;

        if (index < karmaPointsCount) {
            pch = strchr(karmaPoints, ',');
            if (pch != nullptr) {
                *pch = '\0';
            }

            gCustomKarmaFolderDescriptions[index].threshold = atoi(karmaPoints);

            if (pch != nullptr) {
                *pch = ',';
            }

            karmaPoints = pch + 1;
        } else {
            gCustomKarmaFolderDescriptions[index].threshold = INT_MAX;
        }
    }
}

static void customKarmaFolderFree()
{
    gCustomKarmaFolderDescriptions.clear();
}

static int customKarmaFolderGetFrmId()
{
    if (gCustomKarmaFolderDescriptions.empty()) {
        return 47;
    }

    int reputation = gGameGlobalVars[GVAR_PLAYER_REPUTATION];
    for (auto& entry : gCustomKarmaFolderDescriptions) {
        if (reputation < entry.threshold) {
            return entry.frmId;
        }
    }
    return gCustomKarmaFolderDescriptions.back().frmId;
}

static void customTownReputationInit()
{
    char* reputationList = nullptr;
    configGetString(&gSfallConfig, SFALL_CONFIG_MISC_KEY, SFALL_CONFIG_CITY_REPUTATION_LIST_KEY, &reputationList);
    if (reputationList != nullptr && *reputationList == '\0') {
        reputationList = nullptr;
    }

    char* curr = reputationList;
    while (curr != nullptr) {
        char* next = strchr(curr, ',');
        if (next != nullptr) {
            *next = '\0';
        }

        char* sep = strchr(curr, ':');
        if (sep != nullptr) {
            *sep = '\0';

            TownReputationEntry entry;
            entry.city = atoi(curr);
            entry.gvar = atoi(sep + 1);
            gCustomTownReputationEntries.push_back(std::move(entry));

            *sep = ':';
        }

        if (next != nullptr) {
            *next = ',';
            curr = next + 1;
        } else {
            curr = nullptr;
        }
    }

    if (gCustomTownReputationEntries.empty()) {
        gCustomTownReputationEntries.resize(TOWN_REPUTATION_COUNT);

        for (int index = 0; index < TOWN_REPUTATION_COUNT; index++) {
            gCustomTownReputationEntries[index].gvar = gTownReputationEntries[index].gvar;
            gCustomTownReputationEntries[index].city = gTownReputationEntries[index].city;
        }
    }
}

static void customTownReputationFree()
{
    gCustomTownReputationEntries.clear();
}

} // namespace fallout
