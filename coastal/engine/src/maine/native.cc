#include "maine/town-life.h"
#include "native.h"
#include "character.h"
#include "field-ui.h"
#include "material-ui.h"
#include "painted-button.h"
#include <deque>
#include <map>
#include "../animation.h"
#include "../party_member.h"
#include "../tile.h"
#include "../proto_types.h"
#include <vector>
#include "shared/native-integration/runtime.h"
#include "shared/native-integration/test-lab.h"
#include "shared/native-integration/live-careers.h"
#include "shared/native-integration/live-services.h"
#include "shared/native-integration/live-story.h"
#include "../item.h"
#include "../critter.h"
#include "../interface.h"
#include "../random.h"
#include "../proto_types.h"
#include "../skill.h"
#include "../combat.h"
#include "../display_monitor.h"
#include "../dbox.h"
#include "../draw.h"
#include "../pipboy.h"
#include "../word_wrap.h"
#include <cstring>
#include <optional>
#include <cstdio>
#include "../art.h"
#include "../scripts.h"
#include "../map.h"
#include "../stat.h"
#include "../object.h"
#include "../debug.h"
#include "../window_manager.h"
#include "../text_font.h"
#include "../svga.h"
#include "../color.h"
#include "../palette.h"
#include "../input.h"
#include "../mouse.h"
#include "../game.h"
#include "../worldmap.h"
#include "../kb.h"

namespace fallout {
static std::optional<maine::integration::Runtime> session;
static int origin=0, profession=0;
static bool clockError=false;
using Trail = std::array<char, 5000>;
static std::map<int, Trail> trails;
static std::map<int, bool> companionFollowOrders;
static int companionOrderMap = -1;
constexpr unsigned maxCompanionOrders = 32;
static void syncCompanionOrderDistrict()
{
    const int map = mapGetCurrentMap();
    if (map == companionOrderMap) return;
    for (auto it = companionFollowOrders.begin(); it != companionFollowOrders.end();) {
        if (!it->second) it = companionFollowOrders.erase(it);
        else ++it;
    }
    companionOrderMap = map;
}

void maineSetCompanionFollow(Object* actor, bool follow)
{
    if (actor == nullptr || !objectIsPartyMember(actor)) return;
    syncCompanionOrderDistrict();
    if (companionFollowOrders.size() >= maxCompanionOrders && !companionFollowOrders.count(actor->pid)) return;
    const auto prior = companionFollowOrders.find(actor->pid);
    if (!follow && prior != companionFollowOrders.end() && prior->second) {
        reg_anim_clear(actor);
    }
    companionFollowOrders[actor->pid] = follow;
}

const char* maineCompanionTravelOrder(const Object* actor)
{
    if (actor == nullptr || companionOrderMap != mapGetCurrentMap()) return "Travel: Standard";
    const auto it = companionFollowOrders.find(actor->pid);
    if (it == companionFollowOrders.end()) return "Travel: Standard";
    return it->second ? "Travel: Following" : "Travel: Waiting here";
}

const char* maineCompanionTravelBadge(const Object* actor)
{
    if (actor == nullptr || companionOrderMap != mapGetCurrentMap()) return "";
    const auto it = companionFollowOrders.find(actor->pid);
    if (it == companionFollowOrders.end()) return "";
    return it->second ? "FOLLOW" : "WAIT";
}

void maineUpdateCompanions()
{
    syncCompanionOrderDistrict();
    if (companionFollowOrders.empty() || gDude == nullptr || gDude->tile < 0
        || gameUiIsDisabled() || isInCombat() || GameMode::getCurrentGameMode() != 0) return;
    static Uint32 last;
    const Uint32 now = SDL_GetTicks();
    if (now - last < 280) return;
    last = now;
    for (auto* actor : get_all_party_members_objects(false)) {
        const auto order = companionFollowOrders.find(actor->pid);
        if (actor == gDude || order == companionFollowOrders.end() || !order->second
            || actor->tile < 0 || actor->tile >= 40000 || actor->elevation != gDude->elevation || !critterIsActive(actor)
            || tileDistanceBetween(actor->tile, gDude->tile) < 4
            || animationIsBusy(actor) != 0) continue;
        if (reg_anim_begin(0) == 0
            && animationRegisterMoveToObject(actor, gDude, -1, 0) == 0) {
            reg_anim_end();
        }
    }
}

static unsigned travelFlags;
static std::array<unsigned, 2> merchantStockDay{};
static int currentDistrict = -1;
static int previousDistrict = -1;
int mainePreviousDistrict() { return previousDistrict; }

struct Lead { int pid, firstMap, lastMap; const char* town; const char* hint; };
static constexpr Lead leads[] = {
    {16777763, 219, 222, "Portland", "Start at the port and ask the dock trader about supplies."},
    {16777755, 205, 206, "Kittery", "Follow the yard road through town toward the row of houses."},
    {16777864, 294, 294, "Biddeford", "Follow the district road to the mill side of Biddeford."},
    {16777935, 347, 347, "Old Orchard Beach", "Follow the road to the other coastal district."},
    {16777790, 220, 220, "Congress Street", "Follow the inland road from Portland's port."},
    {16777895, 239, 239, "Ogunquit", "Use the world map to reach Ogunquit from Wells."},
    {16777915, 346, 347, "Old Orchard Beach", "Use the world map to continue up the coast from Ogunquit."},
};
// Bits 8 and 9 belong to the two merchants in existing TRV1 saves.
static constexpr unsigned leadMask(unsigned index) { return 1u << (index * 2 + (index >= 4 ? 2 : 0)); }
static_assert(std::size(leads) <= 7); // Higher bits store the pin and shipment quest.
constexpr unsigned pinShift = 16;
constexpr unsigned pinMask = 15u << pinShift;
constexpr unsigned questShift = 20;
constexpr unsigned questMask = 7u << questShift;
constexpr unsigned shipmentPin = 8;
enum Shipment { Unheard, FindLedger, Report, RepairedLedger, Reported };
// The existing save extension reserves bits below 23 for leads and shipment.
constexpr unsigned deliveryShift = 23;
constexpr unsigned deliveryMask = 7u << deliveryShift;
constexpr unsigned deliveryPin = 9;
constexpr unsigned coastPin = 11;
constexpr unsigned justinPin = 12;
struct CoastStop { int pid, first, last, extra, town; const char* place; const char* who; };
static constexpr CoastStop coastStops[] = {
    {16777705, 181, 185, 0, 0, "York", "Avery Ames"},
    {16777902, 239, 239, 336, 1, "Wells", "Drew Lane"},
    {16777864, 293, 294, 0, 2, "Biddeford", "Riley Jones"},
    {16777935, 346, 347, 0, 3, "Old Orchard", "Cameron Norton"},
    {16777763, 219, 222, 0, 4, "Portland", "Quinn Dyer"},
};
static bool stopHasMap(const CoastStop& stop, int map)
{
    return (map >= stop.first && map <= stop.last) || (stop.extra != 0 && map == stop.extra);
}
static bool coastMap(int map)
{
    for (const auto& stop : coastStops) {
        if (stopHasMap(stop, map)) return true;
    }
    return false;
}
enum Delivery { DeliveryNew, CheckRoad, BringReport, FixedCart, ArrangedSupplies, FoundBypass, DeliveryPaid };
static unsigned deliveryState() { return (travelFlags & deliveryMask) >> deliveryShift; }
static void setDelivery(Delivery state)
{
    travelFlags = (travelFlags & ~deliveryMask) | (unsigned(state) << deliveryShift);
}
constexpr unsigned recoverCrate = 1u << 27;
constexpr unsigned broughtFuel = 1u << 28;
constexpr unsigned broughtMedicine = 1u << 29;
constexpr unsigned yorkWellRepaired = 1u << 30;

bool maineIsYorkWell(Object* object)
{
    return object && mapGetCurrentMap() == 181 && object->elevation == 0
        && object->tile == yorkWellTile && object->pid == 0x020001C2;
}

bool maineYorkWellRepaired()
{
    return (travelFlags & yorkWellRepaired) != 0;
}

constexpr unsigned yorkStreetlampRepaired = 1u << 31;
constexpr int streetlampPid = 0x020000F8;

bool maineIsYorkStreetlamp(Object* object)
{
    return object && mapGetCurrentMap() == 181 && object->elevation == 0
        && object->tile == yorkStreetlampTile && object->pid == streetlampPid;
}

static bool yorkStreetlampIsLit()
{
    const int time = gameTimeGetHour();
    return (travelFlags & yorkStreetlampRepaired) && (time >= 1800 || time < 600);
}

bool maineYorkLampLit()
{
    return yorkStreetlampIsLit();
}

static bool yorkMarketOpen();

bool maineMerchantOpen(int pid)
{
    const auto* who = ::maine::town_life::find(pid);
    if (who == nullptr || !who->merchant) return true;
    if (pid == 16777710 && mapGetCurrentMap() == 181) return yorkMarketOpen();
    return ::maine::town_life::open(gameTimeGetHour());
}

bool maineIsForageSpot(Object* object)
{
    if (object == nullptr || PID_TYPE(object->pid) != OBJ_TYPE_SCENERY || object->sid != -1) return false;
    if ((object->pid & 0xFFFFFF) == 262) return true;
    const char* path = artBuildFilePath(object->fid);
    if (path == nullptr) return false;
    char name[64];
    const char* base = path;
    for (const char* scan = path; *scan != '\0'; ++scan) {
        if (*scan == '\\' || *scan == '/') base = scan + 1;
    }
    int length = 0;
    for (; base[length] != '\0' && length < static_cast<int>(sizeof(name) - 1); ++length) {
        char letter = base[length];
        if (letter >= 'A' && letter <= 'Z') letter = static_cast<char>(letter - 'A' + 'a');
        name[length] = letter;
    }
    name[length] = '\0';
    return std::strstr(name, "tree") != nullptr || std::strstr(name, "snow") != nullptr
        || std::strstr(name, "spruce") != nullptr || std::strstr(name, "pine") != nullptr;
}

static bool yorkMarketOpen()
{
    return ::maine::town_life::yorkMarketOpen(gameTimeGetHour(), (travelFlags & yorkStreetlampRepaired) != 0);
}

const char* maineYorkMarketStatus(int pid)
{
    if (pid != 16777710 || mapGetCurrentMap() != 181 || deliveryState() != DeliveryPaid) return nullptr;
    const int time = gameTimeGetHour();
    if (::maine::town_life::open(time)) return "Jordan Ames: Shop's open. If you've got goods, I've got time.";
    if (yorkMarketOpen()) return "Jordan Ames: Lamp works, so I'll take your junk until nine.";
    if (time >= 1800 && time < 2100) return "Jordan Ames: Done at dusk until somebody fixes that lamp.";
    return "Jordan Ames: Closed. Come back at eight with something I can sell.";
}

static void updateYorkStreetlamp()
{
    if (mapGetCurrentMap() != 181 || !gDude || gDude->elevation != 0) return;
    for (auto* obj = objectFindFirstAtLocation(0, yorkStreetlampTile); obj; obj = objectFindNextAtLocation()) {
        if (!maineIsYorkStreetlamp(obj)) continue;
        const bool lit = yorkStreetlampIsLit();
        const int radius = lit ? 8 : 0;
        const int intensity = lit ? 65536 : 0;
        if (obj->lightDistance != radius || obj->lightIntensity != intensity) {
            objectSetLight(obj, radius, intensity, nullptr);
            tileWindowRefresh();
        }
        break;
    }
}

const char* maineYorkRecoveryDescription(Object* object)
{
    if (maineIsYorkWell(object)) {
        return maineYorkWellRepaired() ? "York's repaired well draws clean water."
            : "The crank is loose and the chain has slipped. Use the well to spend twenty minutes repairing it.";
    }
    if (maineIsYorkStreetlamp(object)) {
        if (!(travelFlags & yorkStreetlampRepaired)) {
            return "The lantern by the well is out. Repair it to give Jordan enough light to trade after dusk.";
        }
        return yorkStreetlampIsLit() ? "The repaired streetlamp lights the lane by the well."
            : "The streetlamp is repaired. It comes on at dusk.";
    }
    return nullptr;
}

bool maineUseForage(Object* user, Object* target)
{
    if (!maineIsForageSpot(target)) return false;
    if (user != gDude) return true;
    const char* message;
    if (isInCombat() || user->elevation != target->elevation || tileDistanceBetween(user->tile, target->tile) > 2) {
        message = "Stand beside the tree or snowbank outside combat to forage.";
    } else {
        message = maineServiceAction(16, 0);
        if (message != nullptr && std::strncmp(message, "Already", 7) != 0 && std::strncmp(message, "Not enough", 10) != 0
            && std::strncmp(message, "Live ", 5) != 0 && std::strncmp(message, "Clock", 5) != 0) {
            gameTimeAddSeconds(10 * 60);
        }
    }
    char line[140];
    snprintf(line, sizeof(line), "%s", message != nullptr ? message : "Nothing to forage.");
    displayMonitorAddMessage(line);
    return true;
}

const char* maineForageDescription(Object* object)
{
    if (!maineIsForageSpot(object)) return nullptr;
    return "Snow is caught in the branches. Use it to forage. Outdoorsman decides what you find.";
}

static bool artNameHas(Object* object, const char* needle)
{
    const char* path = artBuildFilePath(object->fid);
    if (path == nullptr || needle == nullptr) return false;
    char name[64];
    const char* base = path;
    for (const char* scan = path; *scan != '\0'; ++scan) {
        if (*scan == '\\' || *scan == '/') base = scan + 1;
    }
    int length = 0;
    for (; base[length] != '\0' && length < static_cast<int>(sizeof(name) - 1); ++length) {
        char letter = base[length];
        if (letter >= 'A' && letter <= 'Z') letter = static_cast<char>(letter - 'A' + 'a');
        name[length] = letter;
    }
    name[length] = '\0';
    return std::strstr(name, needle) != nullptr;
}

bool maineIsWorkSpot(Object* object)
{
    if (object == nullptr || PID_TYPE(object->pid) != OBJ_TYPE_SCENERY || object->sid != -1) return false;
    if (maineIsForageSpot(object) || maineIsYorkWell(object) || maineIsYorkStreetlamp(object)) return false;
    const auto* street = ::maine::town_life::district(mapGetCurrentMap());
    if (street != nullptr && object->elevation == 0 && tileDistanceBetween(object->tile, street->workTile) <= 2) return true;
    return artNameHas(object, "wood") || artNameHas(object, "crate") || artNameHas(object, "bench");
}

bool maineUseWork(Object* user, Object* target)
{
    if (!maineIsWorkSpot(target)) return false;
    if (user != gDude) return true;
    const char* message;
    if (isInCombat() || user->elevation != target->elevation || tileDistanceBetween(user->tile, target->tile) > 2) {
        message = "Stand beside the work pile outside combat.";
    } else {
        const int time = gameTimeGetHour();
        const bool day = ::maine::town_life::open(time);
        if (!day && !dudeIsSneaking()) {
            message = "It's shut for the night. Sneak if you mean to force the cache.";
        } else {
            message = maineServiceAction(day ? 8 : 18, 0);
            if (message != nullptr && (std::strncmp(message, "Supply job", 10) == 0 || std::strncmp(message, "The cache", 9) == 0 || std::strncmp(message, "The lock", 8) == 0)) {
                gameTimeAddSeconds((day ? 20 : 10) * 60);
            }
        }
    }
    char line[160];
    snprintf(line, sizeof(line), "%s", message != nullptr ? message : "Nothing to do here.");
    displayMonitorAddMessage(line);
    return true;
}

void maineRoadWear(bool inCar)
{
    if (!session || clockError || !session->survival) return;
    auto& needs = session->needs;
    if (!inCar) needs[2] = std::min(100, needs[2] + 2);
    needs[3] = std::min(100, needs[3] + 1);
    if (!inCar && (needs[2] == 40 || needs[2] == 80)) {
        char line[80];
        snprintf(line, sizeof(line), "%s", needs[2] >= 80 ? "The walk is freezing you." : "The road is taking the warmth out of you.");
        displayMonitorAddMessage(line);
    }
}

bool maineUseYorkRecovery(Object* user, Object* target)
{
    if (!user || user != gDude) return false;
    const bool well = maineIsYorkWell(target);
    if (!well && !maineIsYorkStreetlamp(target)) return false;
    const unsigned repaired = well ? yorkWellRepaired : yorkStreetlampRepaired;
    const char* message;
    if (isInCombat() || objectGetDistanceBetween(user, target) > 1 || user->elevation != target->elevation) {
        message = "Stand beside it outside combat to make the repair.";
    } else if (travelFlags & repaired) {
        message = maineYorkRecoveryDescription(target);
    } else if (!session || clockError) {
        message = "York's recovery progress is unavailable in this save.";
    } else {
        travelFlags |= repaired;
        gameTimeAddSeconds((well ? 20 : 15) * 60);
        if (!well) updateYorkStreetlamp();
        message = well ? "You reseat the chain and tighten the crank. York's well works again."
            : "You fix the lantern by the well. It will light the lane from dusk to dawn.";
    }
    char line[112];
    snprintf(line, sizeof(line), "%s", message);
    displayMonitorAddMessage(line);
    return true;
}

struct DeliveryProp { int pid, tile; };
constexpr DeliveryProp deliveryProps[] = {{33554800, 19318}, {33554833, 19316}, {33554834, 19518}};

static void updateDeliveryScenery()
{
    if (!gDude || gDude->elevation != 0) return;
    if (mapGetCurrentMap() == 183 && deliveryState() != DeliveryNew && deliveryState() != DeliveryPaid) {
        for (unsigned i = 0; i < std::size(deliveryProps); ++i) {
            const auto& prop = deliveryProps[i];
            if ((i == 1 && (travelFlags & broughtFuel)) || (i == 2 && (travelFlags & broughtMedicine))
                || objectFindFirstAtLocation(0, prop.tile)) continue;
            Object* scenery = nullptr;
            if (objectCreateWithFidPid(&scenery, -1, prop.pid) == -1) continue;
            scenery->flags |= OBJECT_NO_BLOCK | OBJECT_LIGHT_THRU;
            Rect rect;
            if (objectSetLocation(scenery, prop.tile, 0, &rect) == -1) objectDestroy(scenery, nullptr);
            else tileWindowRefreshRect(&rect, 0);
        }
    }
    if (mapGetCurrentMap() == 181 && deliveryState() == DeliveryPaid && (travelFlags & broughtFuel)) {
        const int time = gameTimeGetHour();
        const bool dark = time >= 1800 || time < 600;
        const int radius = dark ? 8 : 5;
        const int intensity = dark ? 65536 : 32768;
        for (auto* obj = objectFindFirstAtElevation(0); obj; obj = objectFindNextAtElevation()) {
            if (obj->pid != streetlampPid || maineIsYorkStreetlamp(obj) || obj->lightDistance == radius) continue;
            Rect rect;
            if (objectSetLight(obj, radius, intensity, &rect) == 0) tileWindowRefreshRect(&rect, 0);
        }
    }
}

bool maineInspectDeliveryProp(Object* target, void (*notify)(char*))
{
    if (!target || !notify || !gDude || mapGetCurrentMap() != 183 || target->elevation != 0
        || gDude->elevation != 0
        || deliveryState() == DeliveryNew) return false;
    for (unsigned index = 0; index < std::size(deliveryProps); ++index) {
        const auto& prop = deliveryProps[index];
        if (target->pid != prop.pid || target->tile != prop.tile) continue;
        char line[128];
        const char* text = "The handcart is stuck in the slush. The axle has split.";
        if (index != 0) {
            text = index == 1 ? "A weathered crate marked LAMP FUEL." : "A weathered crate marked MEDICINE.";
            if ((travelFlags & recoverCrate) && tileDistanceBetween(gDude->tile, target->tile) > 4) {
                text = "Step closer to the crate to recover it.";
            } else if ((travelFlags & recoverCrate) && !isInCombat()) {
                const char* body[] = {text, "You can carry one crate back to York."};
                if (showDialogBox("Recover this crate?", body, 2, 0, 0, _colorTable[32308],
                        nullptr, _colorTable[32308], DIALOG_BOX_YES_NO) == 1 && !_game_user_wants_to_quit) {
                    travelFlags = (travelFlags & ~recoverCrate) | (index == 1 ? broughtFuel : broughtMedicine);
                    text = "Crate secured. Take it to Jordan in York Village.";
                    Rect rect;
                    if (objectHide(target, &rect) == 0) tileWindowRefreshRect(&rect, 0);
                }
            }
        }
        snprintf(line, sizeof(line), "%s", text);
        notify(line);
        return true;
    }
    return false;
}

static const char* deliveryJournalEntry()
{
    switch (deliveryState()) {
    case CheckRoad: return maine::story::beat("delivery", 0)->journal;
    case BringReport: case FixedCart: case ArrangedSupplies: case FoundBypass:
        if (travelFlags & recoverCrate) return maine::story::beat("delivery", 1)->journal;
        return "Report back to Jordan Ames in York Village.";
    case DeliveryPaid: return maine::story::beat("delivery", 0)->done;
    default: return nullptr;
    }
}
static unsigned pinnedLead() { return (travelFlags & pinMask) >> pinShift; }
static unsigned shipmentState() { return (travelFlags & questMask) >> questShift; }
static void setShipment(unsigned state)
{
    travelFlags = (travelFlags & ~questMask) | (state << questShift);
}
static void togglePin(unsigned pin)
{
    travelFlags = (travelFlags & ~pinMask) | ((pinnedLead() == pin ? 0u : pin) << pinShift);
}
const char* mainePinnedDestination()
{
    const auto pin = pinnedLead();
    if (pin == coastPin && session && session->coastStep >= 0 && session->coastStep <= 4) {
        const char* where[] = {"York", "Wells", "Biddeford mill", "Old Orchard", "Portland docks"};
        return where[session->coastStep];
    }
    if (pin == justinPin && session && session->justinStep >= 0 && session->justinStep < 5) return "Harmony";
    if (pin == deliveryPin) {
        if (deliveryState() == CheckRoad) return "York road exit";
        if (deliveryState() >= BringReport && deliveryState() < DeliveryPaid) return (travelFlags & recoverCrate) ? "Roadside cart" : "York Village";
        return nullptr;
    }
    if (pin == shipmentPin) {
        if (shipmentState() == FindLedger) return "To Portland docks";
        if (shipmentState() == Report) return "To Kittery yard";
        return nullptr;
    }
    return pin > 0 && pin <= std::size(leads) ? leads[pin - 1].town : nullptr;
}
bool maineExitMatchesPin(int map)
{
    const auto pin = pinnedLead();
    if (pin == coastPin && session && session->coastStep >= 0 && session->coastStep <= 4) {
        return stopHasMap(coastStops[session->coastStep], map);
    }
    if (pin == justinPin) return map == 152 || map == 157;
    if (pin == deliveryPin) {
        return (deliveryState() == CheckRoad && map == 183)
            || (deliveryState() >= BringReport && deliveryState() < DeliveryPaid && !(travelFlags & recoverCrate) && map == 181);
    }
    if (pin == shipmentPin) {
        return (shipmentState() == FindLedger && map == 219)
            || (shipmentState() == Report && map == 204);
    }
    return pin > 0 && pin <= std::size(leads)
        && map >= leads[pin - 1].firstMap && map <= leads[pin - 1].lastMap;
}
static const char* shipmentJournalEntry()
{
    switch (shipmentState()) {
    case FindLedger: return maine::story::beat("shipment", 1)->journal;
    case Report: return maine::story::beat("shipment", 2)->journal;
    case RepairedLedger: return maine::story::beat("shipment", 3)->done;
    case Reported: return maine::story::beat("shipment", 3)->miss;
    default: return nullptr;
    }
}
constexpr int trailLimit = 512 * ELEVATION_COUNT;
static int trailKey(int elevation)
{
    const int map = mapGetCurrentMap();
    return map >= 0 && map < 512 && elevation >= 0 && elevation < ELEVATION_COUNT
        ? map * ELEVATION_COUNT + elevation : -1;
}
bool maineWalked(int tile, int elevation)
{
    if (tile < 0 || tile >= 40000) return false;
    const auto it = trails.find(trailKey(elevation));
    return it != trails.end() && (it->second[tile / 8] & (1 << (tile % 8))) != 0;
}
void maineRecordLead(int pid, bool)
{
    const auto notify = [](const char* message) {
        char line[160];
        snprintf(line, sizeof(line), "%s", message);
        displayMonitorAddMessage(line);
    };
    if (pid == 16777710 && mapGetCurrentMap() == 181) {
        if (deliveryState() == DeliveryNew) {
            const char* body[] = {maine::story::beat("delivery", 0)->say};
            if (showDialogBox("Overdue Delivery", body, 1, 0, 0, _colorTable[32308], nullptr,
                    _colorTable[32308], DIALOG_BOX_YES_NO) == 1 && !_game_user_wants_to_quit) {
                setDelivery(CheckRoad);
                togglePin(deliveryPin);
                notify("New job: Find Quinn Ames at the York road exit.");
            }
        } else if (deliveryState() >= BringReport && deliveryState() < DeliveryPaid) {
            if (travelFlags & recoverCrate) {
                notify("Jordan Ames: Those crates are still by the cart. Bring one back.");
                return;
            }
            Object* pay = nullptr;
            if (gDude && objectCreateWithFidPid(&pay, -1, 276) == 0) {
                if (itemAdd(gDude, pay, 2) == 0) {
                    setDelivery(DeliveryPaid);
                    if (pinnedLead() == deliveryPin) togglePin(deliveryPin);
                    notify("Jordan Ames: Dry enough. Here's scrap. I'll send another cart.");
                } else {
                    objectDestroy(pay, nullptr);
                }
            }
        }
    } else if (pid == 16777712 && mapGetCurrentMap() == 183 && deliveryState() == CheckRoad) {
        const int job = session ? session->world.primary : -1;
        const char* offer = job == 0 ? "Repair the cart axle?"
            : job == 4 ? "Arrange a replacement load with the roadside broker?"
            : job == 3 ? "Show Quinn a sheltered route around the ice?" : nullptr;
        const char* body[] = {maine::story::beat("delivery", 1)->say,
            offer ? offer : "Tell Jordan the crates are dry. I need another cart before dark, or this load is gone."};
        const int choice = showDialogBox("York road exit", body, 2, 0, 0, _colorTable[32308],
            nullptr, _colorTable[32308], offer ? DIALOG_BOX_YES_NO : 0);
        if (choice >= 0 && !_game_user_wants_to_quit) {
            setDelivery(offer && choice == 1
                ? (job == 0 ? FixedCart : job == 4 ? ArrangedSupplies : FoundBypass) : BringReport);
            travelFlags |= recoverCrate;
            notify("Overdue Delivery: Inspect a crate by the cart and bring one back to Jordan.");
        }
    }
    if (pid == 16777755 && shipmentState() == Unheard) {
        if (!session || session->coastStep < 1) {
            notify(maine::story::beat("shipment", 0)->say);
        } else {
            setShipment(FindLedger);
            notify(maine::story::beat("shipment", 1)->say);
        }
    } else if (pid == 16777790 && shipmentState() == FindLedger) {
        setShipment(Report);
        notify(maine::story::beat("shipment", 2)->say);
    } else if (pid == 16777755 && shipmentState() == Report) {
        const bool repaired = gDude != nullptr && skillRoll(gDude, SKILL_REPAIR, 0, nullptr) >= ROLL_SUCCESS;
        setShipment(repaired ? RepairedLedger : Reported);
        if (pinnedLead() == shipmentPin) togglePin(shipmentPin);
        notify(repaired ? maine::story::beat("shipment", 3)->done : maine::story::beat("shipment", 3)->miss);
    }

    for (unsigned i = 0; i < std::size(leads); ++i) {
        if (leads[i].pid == pid) travelFlags |= leadMask(i);
    }
}
struct MerchantSupply { int pid; int limit; };

static bool stockMerchant(Object* trader, const MerchantSupply* supplies, size_t count)
{
    for (size_t index = 0; index < count; ++index) {
        const auto& supply = supplies[index];
        int present = 0;
        const auto& inventory = trader->data.inventory;
        for (int i = 0; i < inventory.length && present < supply.limit; ++i) {
            if (inventory.items[i].item->pid == supply.pid) {
                present += std::min(inventory.items[i].quantity, supply.limit - present);
            }
        }
        if (present >= supply.limit) continue;
        Object* stock = nullptr;
        if (objectCreateWithFidPid(&stock, -1, supply.pid) == -1) return false;
        if (itemAdd(trader, stock, supply.limit - present) == -1) {
            objectDestroy(stock, nullptr);
            return false;
        }
    }
    return true;
}

bool maineStockTrader(Object* trader)
{
    if (trader->pid == 16777710 && mapGetCurrentMap() == 181) {
        if (deliveryState() != DeliveryPaid || !yorkMarketOpen()) return false;
        constexpr unsigned yorkStocked = 1u << 26;
        const MerchantSupply supplies[] = {
            {PROTO_ID_HEALING_POWDER, 4}, {PROTO_ID_FLARE, 4},
            {PROTO_ID_STIMPACK, (travelFlags & broughtMedicine) ? 6 : 2}, {PROTO_ID_MONEY, 80},
        };
        // Saved alongside the job state so reopening trade or reloading
        // cannot refill the first shipment after the player buys from it.
        if (!(travelFlags & yorkStocked) && stockMerchant(trader, supplies, std::size(supplies))) {
            travelFlags |= yorkStocked;
        }
        return true;
    }

    const int merchant = trader->pid == 16777755 ? 0 : trader->pid == 16777792 ? 1 : -1;
    if (merchant < 0) return false;
    const unsigned bit = 1u << (8 + merchant);
    const unsigned day = 1 + gameTimeGetTime() / (24u * GAME_TIME_TICKS_PER_HOUR);
    auto& last = merchantStockDay[merchant];
    if ((travelFlags & bit) && last == 0) {
        // TRV1 recorded an initial stock grant but did not keep a date.
        last = day;
        return true;
    }
    if (last != 0 && (day < last || day - last < 3)) return true;

    static constexpr MerchantSupply supplies[][3] = {
        {{PROTO_ID_STIMPACK, 4}, {PROTO_ID_FLARE, 6}, {PROTO_ID_MONEY, 100}},
        {{PROTO_ID_RADAWAY, 4}, {PROTO_ID_GEIGER_COUNTER_I, 1}, {PROTO_ID_MONEY, 120}},
    };
    if (!stockMerchant(trader, supplies[merchant], std::size(supplies[merchant]))) return true;
    travelFlags |= bit;
    last = day;
    return true;
}
static void trackTravel()
{
    if (gDude == nullptr || gDude->tile < 0 || gDude->tile >= 40000) return;
    const int key = trailKey(gDude->elevation);
    if (key < 0) return;
    const int map = mapGetCurrentMap();
    if (map != currentDistrict) {
        previousDistrict = currentDistrict;
        currentDistrict = map;
    }
    auto& bytes = trails[key];
    // Reveal a small area around the route while clipping the map grid.
    const int x = gDude->tile % 200;
    const int y = gDude->tile / 200;
    for (int row = std::max(0, y - 4); row <= std::min(199, y + 4); ++row) {
        for (int col = std::max(0, x - 4); col <= std::min(199, x + 4); ++col) {
            const int tile = row * 200 + col;
            bytes[tile / 8] |= 1 << (tile % 8);
        }
    }
    for (unsigned i = 0; i < std::size(leads); ++i) {
        if (map >= leads[i].firstMap && map <= leads[i].lastMap) travelFlags |= (leadMask(i) << 1);
    }
}

static std::optional<maine::lab::Lab> testLab;
// Native palette-indexed field journal. Button image memory lives until
// after windowDestroy (graphic buttons do not own their image buffers).
class FieldPanel {
    using Rect=maine::field_ui::Rect;
    int win,height;
    std::deque<std::vector<unsigned char>> images;
    static unsigned char rgb(int r,int g,int b){return _colorTable[(r<<10)|(g<<5)|b];}
    static maine::material_ui::Colors materials(){return {rgb(4,3,2),rgb(8,6,4),rgb(12,9,6),rgb(5,4,3),rgb(12,7,4),rgb(17,10,5),0,0,0,rgb(18,15,10)};}
    void fill(Rect r,unsigned char c){maine::field_ui::fill(windowGetBuffer(win),600,600,height,r,c);}
public:
    FieldPanel(int w,int h):win(w),height(h){
        maine::material_ui::texture(windowGetBuffer(win),600,600,height,{0,0,600,height},materials(),false);
        mainePaintWindow(windowGetBuffer(win), 600, height);
        maineWindowTrueColor(win, windowGetBuffer(win), 600, height);
    }
    void text(int x,int y,int w,const char* label,bool heading=false){
        int fh=fontGetLineHeight();
        if(x<0||y<0||w<=0||x+w>600||fh<=0||y+fh>height)return;
        auto str=maine::field_ui::fit(label,w,[](const char* t){return fontGetStringWidth(t);});
        fontDrawText(windowGetBuffer(win)+y*600+x,str.c_str(),w,600,heading?rgb(31,28,20):rgb(28,26,20));
    }
    void line(int y,const char* label){text(12,y,576,label,y==8);}
    void rule(int y){fill({12,y,576,1},rgb(14,11,7));}
    bool button(Rect r,int event,const char* label,bool selected=false,bool enabled=true){
        if(!maine::field_ui::inside(r,height))return false;
        auto make=[&](bool down){
            images.emplace_back(r.w*r.h,rgb(6,5,3));auto& im=images.back();
            mainePaintButton(im.data(), r.w, r.h, !enabled ? MaineButtonState::Disabled
                : down ? MaineButtonState::Pressed : selected ? MaineButtonState::Selected : MaineButtonState::Normal);
            int fh=fontGetLineHeight();
            if(fh>0&&fh<=r.h-4){
                auto str=maine::field_ui::fit(label,r.w-14,[](const char* t){return fontGetStringWidth(t);});
                int x=7,y=(r.h-fh)/2;
                fontDrawText(im.data()+y*r.w+x,str.c_str(),r.w-x-4,r.w,!enabled?rgb(21,20,17):selected?rgb(31,28,16):rgb(28,26,20));
            }
            return im.data();
        };
        auto* up=make(false);auto* down=make(true);
        if(!enabled){ // Draw disabled button without a hit target.
            auto* dest=windowGetBuffer(win);
            for(int y=0;y<r.h;y++)std::copy_n(up+y*r.w,r.w,dest+(r.y+y)*600+r.x);
            return true;
        }
        return buttonCreate(win,r.x,r.y,r.w,r.h,-1,-1,-1,event,up,down,nullptr,0)>=0;
    }
};
// Native touch-capable choice panel, after the existing SPECIAL editor.
bool maineChooseOrigin(){
    using namespace maine::field_ui;
    if(screenGetWidth()<width||screenGetHeight()<originHeight){
        debugPrint("Maine: background panel requires 600x400; current resolution %dx%d.\n",screenGetWidth(),screenGetHeight());
        showMesageBox("Character background requires a game resolution of at least 600 x 400. Change the game resolution and retry.");
        return false;
    }
    int oldFont=fontGetCurrent(); fontSetCurrent(101);
    bool hidden=cursorIsHidden(); if(hidden)mouseShowCursor();
    colorPaletteLoad("color.pal"); paletteFadeTo(_cmap);
    int b=-1,p=-1; bool accepted=false,done=false;
    while(!done&&!_game_user_wants_to_quit){
        int win=windowCreate((screenGetWidth()-width)/2,(screenGetHeight()-originHeight)/2,width,originHeight,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);
        if(win<0){debugPrint("Maine: background window creation failed.\n");showMesageBox("Could not open the character background window.");break;}
        FieldPanel ui(win,originHeight);bool ok=true,refresh=false;
        ui.line(8,"CHARACTER BACKGROUND");
        ui.text(12,40,198,"BACKGROUND");ui.text(224,40,360,"STARTING PROFESSION");
        for(int i=0;i<6;++i)ok &= ui.button(backgroundRow(i),600+i,maine::backgrounds[i],b==i);
        for(int i=0;i<12;++i)ok &= ui.button(professionRow(i),620+i,maine::professions[i],p==i);
        ui.rule(258);
        char buf[160];
        snprintf(buf,sizeof(buf),"Background: %s",b<0?"Choose one above":maine::backgrounds[b]);ui.line(269,buf);
        if(b>=0)ui.line(286,originNotes[b]);
        if(p>=0){const char* trained=p==1?"Doctor":p==2?"Science":skillNames[maine::content::professionSkill[p]];snprintf(buf,sizeof(buf),"Profession: %s | Novice rank 1 | Training: %s",maine::professions[p],trained);ui.line(308,buf);}
        else ui.line(308,"Profession: Choose a starting career above.");
        ok &= ui.button(confirm,650,"Begin journey",false,ready(b,p));
        ok &= ui.button(cancel,651,"Cancel");
        windowRefresh(win);
        while(ok&&!refresh&&!done&&!_game_user_wants_to_quit){
            sharedFpsLimiter.mark();int key=inputGetInput();
            if(key>=600&&key<606){b=key-600;refresh=true;}
            else if(key>=620&&key<632){p=key-620;refresh=true;}
            else if((key==650||key==KEY_RETURN)&&ready(b,p)){origin=b;profession=p;accepted=true;done=true;}
            else if(key==651||key==KEY_ESCAPE)done=true;
            renderPresent();sharedFpsLimiter.throttle();
        }
        windowDestroy(win);if(!ok){debugPrint("Maine: background button creation failed.\n");showMesageBox("Could not create character background controls.");done=true;}
    }
    paletteFadeTo(gPaletteBlack);if(hidden)mouseHideCursor();fontSetCurrent(oldFont);return accepted;
}
static long long hour(){return gameTimeGetTime()/GAME_TIME_TICKS_PER_HOUR;}
void maineReset(){companionFollowOrders.clear();companionOrderMap=-1;trails.clear();travelFlags=0;merchantStockDay.fill(0);currentDistrict=previousDistrict=-1;session.reset();testLab.reset();clockError=false;}
void maineNewGame(){maineReset();try {session=maine::integration::Runtime::start(origin,profession,hour(),mapGetCurrentMap());}catch(const std::exception& e){debugPrint("Maine init skipped: %s\n",e.what());}}
static void holdCoast();
static const char* justinJournal();
static const char* arcJournal();
void maineUpdate(){trackTravel();updateDeliveryScenery();updateYorkStreetlamp();if(!session||clockError)return;try{auto now=hour();auto map=mapGetCurrentMap();if(now!=session->absoluteHour||maine::integration::knownRegion(map)!=session->region)session->observe(now,map,gDude?skillGetValue(gDude,SKILL_OUTDOORSMAN):0);holdCoast();}catch(const std::exception& e){debugPrint("Maine clock observation disabled: %s\n",e.what());clockError=true;}}
// Write as part of SAVE.DAT so the engine's existing backup/restore covers the extension.
bool maineWriteSave(File* stream)
{
    if (clockError) return false;
    if (!session) return true;
    try {
        maineUpdate();
        if (clockError) return false;
        auto data = maine::integration::frame(*session);
        std::string trailData;
        maine::integration::put32(trailData, travelFlags);
        for (const auto day : merchantStockDay) maine::integration::put32(trailData, day);
        syncCompanionOrderDistrict();
        maine::integration::put32(trailData, companionFollowOrders.size());
        for (const auto& [pid, follows] : companionFollowOrders) {
            maine::integration::put32(trailData, static_cast<unsigned>(pid));
            maine::integration::put32(trailData, follows ? 1u : 0u);
        }
        for (const auto& [key, trail] : trails) {
            maine::integration::put32(trailData, key);
            trailData.append(trail.data(), trail.size());
        }
        data += "TRV3";
        maine::integration::put32(data, maine::integration::checksum(trailData));
        data += trailData;
        return fileWrite(data.data(), 1, data.size(), stream) == data.size();
    } catch (const std::exception& e) {
        debugPrint("Maine extension save failed: %s\n", e.what());
        return false;
    }
}
void maineReadSave(File* stream)
{
    maineReset();
    try {
        const long pos = fileTell(stream);
        const long size = fileGetSize(stream);
        if (pos < 0 || size < pos) throw std::runtime_error("save size");
        if (size == pos) return;
        constexpr size_t entrySize = 4 + Trail{}.size();
        if (size - pos < 12 || size - pos > 16396 + 24 + maxCompanionOrders * 8 + trailLimit * entrySize) {
            throw std::runtime_error("extension size");
        }
        std::string data(size - pos, '\0');
        if (fileRead(data.data(), 1, data.size(), stream) != data.size()) throw std::runtime_error("extension truncated");
        const size_t end = size_t{12} + maine::integration::get32(data, 4);
        if (end > data.size() || end > 16396) throw std::runtime_error("extension frame size");
        auto next = maine::integration::unframe(data.substr(0, end));
        if (next.absoluteHour != hour()) throw std::runtime_error("extension clock mismatch");
        if (end != data.size()) {
            const bool hasOrders = data.compare(end, 4, "TRV3") == 0;
            const bool hasStockDates = hasOrders || data.compare(end, 4, "TRV2") == 0;
            const size_t headerSize = hasOrders ? 24 : hasStockDates ? 20 : 12;
            if (data.size() - end < headerSize
                || (!hasStockDates && data.compare(end, 4, "TRV1") != 0)) {
                throw std::runtime_error("travel frame size");
            }
            const auto payload = data.substr(end + 8);
            if (maine::integration::checksum(payload) != maine::integration::get32(data, end + 4)) {
                throw std::runtime_error("travel checksum");
            }
            travelFlags = maine::integration::get32(payload, 0);
            if (hasStockDates) {
                for (size_t i = 0; i < merchantStockDay.size(); ++i) {
                    merchantStockDay[i] = maine::integration::get32(payload, 4 + 4 * i);
                }
            }
            size_t offset = headerSize - 8;
            if (hasOrders) {
                const auto count = maine::integration::get32(payload, 12);
                if (count > maxCompanionOrders || count * 8 > payload.size() - offset) {
                    throw std::runtime_error("companion order count");
                }
                for (unsigned i = 0; i < count; ++i, offset += 8) {
                    const auto pid = maine::integration::get32(payload, offset);
                    const auto follows = maine::integration::get32(payload, offset + 4);
                    if ((pid >> 24) != OBJ_TYPE_CRITTER || follows > 1
                        || !companionFollowOrders.emplace(static_cast<int>(pid), follows != 0).second) {
                        throw std::runtime_error("companion order");
                    }
                }
                companionOrderMap = mapGetCurrentMap();
            }
            if ((payload.size() - offset) % entrySize != 0) throw std::runtime_error("travel trail size");
            std::map<int, Trail> loaded;
            for (; offset < payload.size(); offset += entrySize) {
                const auto key = maine::integration::get32(payload, offset);
                if (key >= trailLimit || loaded.count(key)) throw std::runtime_error("travel map key");
                std::copy_n(payload.data() + offset + 4, Trail{}.size(), loaded[key].data());
            }
            trails = std::move(loaded);
        }
        next.region = maine::integration::knownRegion(mapGetCurrentMap());
        session = std::move(next);
    } catch (const std::exception& e) {
        maineReset();
        debugPrint("Maine extension load failed; further saves blocked: %s\n", e.what());
        clockError = true;
    }
}
void maineTravelJournal()
{
    struct Entry { unsigned id; const char* title; const char* detail; bool complete; };
    std::vector<Entry> entries;
    if (const auto* detail = deliveryJournalEntry())
        entries.push_back({deliveryPin, "Overdue Delivery", detail, deliveryState() == DeliveryPaid});
    if (session) {
        entries.push_back({coastPin, "Who Holds the State", arcJournal(), session->coastStep >= 5});
        if (const auto* detail = shipmentJournalEntry())
            entries.push_back({shipmentPin, "Missing Shipment", detail, shipmentState() >= RepairedLedger});
        entries.push_back({justinPin, "Harmony Farm", justinJournal(), session->justinStep >= 5});
    }
    for (unsigned i = 0; i < std::size(leads); ++i) {
        if (travelFlags & leadMask(i))
            entries.push_back({i + 1, leads[i].town, leads[i].hint,
                (travelFlags & (leadMask(i) << 1)) != 0});
    }

    constexpr int width = 600, height = 407, pageSize = 6;
    constexpr int firstEntry = 17000, pinEvent = 17020, archiveEvent = 17021;
    const int oldFont = fontGetCurrent();
    fontSetCurrent(101);
    int page = 0;
    int selected = 0;
    bool openArchive = false;
    while (!_game_user_wants_to_quit) {
        const int count = static_cast<int>(entries.size());
        const int window = windowCreate((screenGetWidth() - width) / 2,
            (screenGetHeight() - height) / 2, width, height, _colorTable[0], WINDOW_MODAL | WINDOW_MOVE_ON_TOP);
        if (window == -1) break;
        FieldPanel ui(window, height);
        ui.text(18, 12, 330, "Field Journal", true);
        auto* pixels = windowGetBuffer(window);
        const auto divider = _colorTable[(15 << 10) | (10 << 5) | 6];
        bufferFill(pixels + 49 * width + 235, 2, 295, width, divider);
        ui.text(18, 51, 208, "Tasks and travel leads", true);

        bool controls = ui.button({484, 7, 104, 31}, KEY_ESCAPE, "Close");
        for (int row = 0; row < pageSize && page * pageSize + row < count; ++row) {
            const int index = page * pageSize + row;
            const auto& entry = entries[index];
            char label[96];
            snprintf(label, sizeof(label), "%s%s", entry.complete ? "[Done] " : "", entry.title);
            controls &= ui.button({16, 75 + row * 44, 210, 39}, firstEntry + index, label, selected == index);
        }

        if (count == 0) {
            ui.text(253, 78, 328, "Talk to residents to pick up jobs and travel leads.");
        } else {
            const auto& entry = entries[selected];
            ui.text(253, 65, 325, entry.title, true);
            ui.text(253, 91, 325, entry.complete ? "Complete" : "Open");
            bufferFill(pixels + 117 * width + 253, 326, 1, width, divider);
            short offsets[WORD_WRAP_MAX_COUNT];
            short lines = 0;
            if (wordWrap(entry.detail, 320, offsets, &lines) == 0) {
                for (int i = 1; i < lines && i <= 10; ++i) {
                    const std::string line(entry.detail + offsets[i - 1], offsets[i] - offsets[i - 1]);
                    ui.text(253, 110 + i * 23, 325, line.c_str());
                }
            } else {
                ui.text(253, 135, 325, entry.detail);
            }
            const bool canPin = !entry.complete || entry.id < shipmentPin;
            if (canPin) controls &= ui.button({367, 7, 109, 31}, pinEvent,
                pinnedLead() == entry.id ? "Unpin" : "Pin", pinnedLead() == entry.id);
        }
        controls &= ui.button({16, 357, 100, 37}, KEY_ARROW_LEFT, "Previous", false, page > 0);
        controls &= ui.button({126, 357, 100, 37}, KEY_ARROW_RIGHT, "Next", false, (page + 1) * pageSize < count);
        controls &= ui.button({380, 357, 208, 37}, archiveEvent, "Maps, archives and rest");
        int action = KEY_ESCAPE;
        if (controls) {
            windowRefresh(window);
            while (!_game_user_wants_to_quit) {
                sharedFpsLimiter.mark();
                const int key = inputGetInput();
                if (key == KEY_ESCAPE || key == archiveEvent || (count > 0 && key == pinEvent)
                    || (key >= firstEntry && key < firstEntry + count)
                    || (key == KEY_ARROW_LEFT && page > 0)
                    || (key == KEY_ARROW_RIGHT && (page + 1) * pageSize < count)) {
                    action = key;
                    break;
                }
                renderPresent();
                sharedFpsLimiter.throttle();
            }
        }
        windowDestroy(window);
        if (action == KEY_ESCAPE) break;
        if (action == archiveEvent) { openArchive = true; break; }
        if (action == pinEvent) togglePin(entries[selected].id);
        else if (action == KEY_ARROW_LEFT) selected = --page * pageSize;
        else if (action == KEY_ARROW_RIGHT) selected = ++page * pageSize;
        else selected = action - firstEntry;
    }
    fontSetCurrent(oldFont);
    if (openArchive && !_game_user_wants_to_quit) pipboyOpen(PIPBOY_OPEN_INTENT_UNSPECIFIED);
}
void maineStatus(){maineUpdate();char buf[160];if(!session||clockError){snprintf(buf,sizeof(buf),"Maine regional extension unavailable for this save.");displayMonitorAddMessage(buf);return;}auto& r=*session;snprintf(buf,sizeof(buf),"Maine: day %d | %s | %s",r.world.day,maine::backgrounds[r.world.background],maine::professions[r.world.primary]);displayMonitorAddMessage(buf);if(r.region>=0){auto& t=r.world.towns[r.region];snprintf(buf,sizeof(buf),"Regional snow %d%% | supplies %d | population %d",r.world.snow[r.region],t.stock,t.population);displayMonitorAddMessage(buf);}else {snprintf(buf,sizeof(buf),"No verified regional mapping for this map.");displayMonitorAddMessage(buf);}}
// Live career actions use the existing engine's skill point accounting.
class NativeCareerPlayer final : public maine::integration::CareerPlayer {
    static constexpr int skillIds[4]={SKILL_REPAIR,SKILL_SPEECH,SKILL_BARTER,SKILL_OUTDOORSMAN};
public:
    int special(int i) override {return critterGetStat(gDude,i);}
    int skill(int i) override {return skillGetValue(gDude,skillIds[i]);}
    int skillForJob(int job) override {
        if(job==1) return skillGetValue(gDude,SKILL_DOCTOR);
        if(job==2) return skillGetValue(gDude,SKILL_SCIENCE);
        return skill(maine::content::professionSkill[job]);
    }
    bool spendSkillPoint(int i) override {return skillAdd(gDude,skillIds[i])==0;}
    bool spendForJob(int job) override {
        if(job==1) return skillAdd(gDude,SKILL_DOCTOR)==0;
        if(job==2) return skillAdd(gDude,SKILL_SCIENCE)==0;
        return spendSkillPoint(maine::content::professionSkill[job]);
    }
};
const char* maineCareerAction(int job,int action){
    if(!gDude||isInCombat()||!session||clockError)return "Live career service unavailable.";
    if(action<0||action>5)return "Invalid action.";
    maineUpdate();if(clockError)return "Clock error; career service unavailable.";
    NativeCareerPlayer player;
    return maine::integration::careerAction(*session,player,job,static_cast<maine::integration::CareerAction>(action));
}
// Avoid the upstream nested-container cap-adjust path: only flat wallet transactions.
class NativeServicePlayer final : public maine::integration::ServicePlayer {
public:
    int caps() override {return itemGetTotalCaps(gDude);}
    int hp() override {return critterGetHitPoints(gDude);}
    int maxHp() override {return critterGetStat(gDude,STAT_MAXIMUM_HIT_POINTS);}
    void heal(int amount) override {critterAdjustHitPoints(gDude,amount);interfaceRenderHitPoints(false);}
    void awardXP(int amount) override {pcAddExperience(amount);}
    int projectChance(const maine::integration::Runtime& r) override {NativeCareerPlayer player;return maine::integration::careerChance(r,player,0);}
    int roll() override {return randomBetween(0,99);}
    int theftChance() override {
        int value = skillGetValue(gDude, SKILL_STEAL);
        if (dudeIsSneaking()) value += 45;
        else if (dudeHasState(DUDE_STATE_SNEAKING)) value += 10;
        return value > 95 ? 95 : value;
    }
    int fieldSkill(maine::integration::ServicePlayer::Field field) override {
        int skill = SKILL_OUTDOORSMAN;
        switch (field) {
        case maine::integration::ServicePlayer::Field::Outdoors: skill = SKILL_OUTDOORSMAN; break;
        case maine::integration::ServicePlayer::Field::Aid: skill = SKILL_FIRST_AID; break;
        case maine::integration::ServicePlayer::Field::Doctor: skill = SKILL_DOCTOR; break;
        case maine::integration::ServicePlayer::Field::Speech: skill = SKILL_SPEECH; break;
        case maine::integration::ServicePlayer::Field::Barter: skill = SKILL_BARTER; break;
        case maine::integration::ServicePlayer::Field::Repair: skill = SKILL_REPAIR; break;
        case maine::integration::ServicePlayer::Field::Lock: skill = SKILL_LOCKPICK; break;
        case maine::integration::ServicePlayer::Field::Science: skill = SKILL_SCIENCE; break;
        case maine::integration::ServicePlayer::Field::Gamble: skill = SKILL_GAMBLING; break;
        }
        return skillGetValue(gDude, skill);
    }
    bool changeCaps(int delta) override {
        int before=caps();long long target=static_cast<long long>(before)+delta;
        if(target<0||target>1000000)return false;
        long long flat=0;auto& inv=gDude->data.inventory;
        for(int j=0;j<inv.length;j++)if(inv.items[j].item&&inv.items[j].item->pid==PROTO_ID_MONEY)flat+=inv.items[j].quantity;
        if(flat!=before)return false; // move nested caps into main inventory first
        int result=itemCapsAdjust(gDude,delta);
        return result==0&&caps()==target;
    }
    static bool sameGood(int stored, int want) { return stored == want || (stored & 0xFFFFFF) == want; }
    bool takeGood(int pid, int count) override {
        if (!gDude || count < 1) return false;
        auto& inv = gDude->data.inventory;
        for (int j = 0; j < inv.length; ++j) {
            Object* item = inv.items[j].item;
            if (item == nullptr || !sameGood(item->pid, pid) || inv.items[j].quantity < count) continue;
            return itemRemove(gDude, item, count) == 0;
        }
        return false;
    }
    bool giveGood(int pid, int count) override {
        if (!gDude || count < 1) return false;
        Object* item = nullptr;
        if (objectCreateWithFidPid(&item, -1, pid) != 0 || item == nullptr) return false;
        if (itemAdd(gDude, item, count) != 0) {
            objectDestroy(item, nullptr);
            return false;
        }
        return true;
    }
};
int maineTownCount()
{
    return 5;
}

const char* maineTownName(int index)
{
    static const char* names[] = {
        "York", "Coastal outpost", "River settlement", "Northern crossroads", "Harmony"
    };
    if (index < 0 || index >= 5) return "Town";
    return names[index];
}

int maineTownTrust(int index)
{
    if (!session || index < 0 || index >= 5) return 0;
    return session->world.towns[index].trust;
}

static const char* maineClaimCrv()
{
    if (!gDude || !session || clockError) return "The CR-V is not available.";
    if (session->region != 0 && session->region != 4) return "The CR-V is kept in York or Harmony.";
    NativeServicePlayer player;
    if (gameGetGlobalVar(GVAR_PLAYER_GOT_CAR) == 0) {
        if (!player.takeGood(276, 2)) return "The 2014 Honda CR-V costs two bundles of scrap.";
        gameSetGlobalVar(GVAR_PLAYER_GOT_CAR, 1);
        if (wmCarGasAmount() < 40000) wmCarFillGas(40000 - wmCarGasAmount());
    } else if (wmCarGasAmount() < CAR_FUEL_MAX) {
        if (!player.takeGood(276, 1)) return "A can of gas costs one bundle of scrap.";
        wmCarFillGas(20000);
    }
    if (wmCarIsOutOfGas()) return "The CR-V is still out of gas.";
    if (!wmPartyIsInCar()) wmCarGiveToParty();
    return wmCarGasAmount() >= CAR_FUEL_MAX
        ? "The 2014 Honda CR-V is ready, tank full of gas."
        : "The 2014 Honda CR-V is ready, with gas in the tank.";
}

const char* maineServiceAction(int action,int faction){
    if(!gDude||isInCombat()||!session||clockError)return "Live services unavailable.";
    if(action<0||action>19)return "Invalid service.";
    maineUpdate();if(clockError)return "Clock error; services unavailable.";
    NativeServicePlayer p;
    return maine::integration::serviceAction(*session,p,static_cast<maine::integration::Service>(action),faction);
}

static const char* sideName(int side)
{
    return side == 1 ? "the inland" : side == 2 ? "the north" : "the coast";
}
static int coastTwistNow()
{
    if (session->coastTwist < 0 || session->coastTwist > 2) {
        session->coastTwist = (session->world.day + session->coastStep * 2 + session->world.background) % 3;
    }
    return session->coastTwist;
}
static int twistSkill(int twist)
{
    return twist == 0 ? SKILL_OUTDOORSMAN : twist == 1 ? SKILL_BARTER : SKILL_SPEECH;
}
static const char* twistWord(int twist)
{
    return twist == 0 ? "Outdoorsman" : twist == 1 ? "Barter" : "Speech";
}
static const CoastStop* coastStopOnMap(int map)
{
    for (const auto& stop : coastStops) {
        if (stopHasMap(stop, map)) return &stop;
    }
    return nullptr;
}
static const CoastStop* coastSpeaker(Object* npc)
{
    if (!session || !npc || session->coastStep < 0 || session->coastStep > 4) return nullptr;
    if (deliveryState() == DeliveryNew) return nullptr;
    if (session->coastStep == 4 && (shipmentState() == FindLedger || shipmentState() == Report)) return nullptr;
    const auto& stop = coastStops[session->coastStep];
    const int map = mapGetCurrentMap();
    if (!stopHasMap(stop, map)) return nullptr;
    return &stop;
}
static void pinCoast()
{
    if (pinnedLead() != coastPin) travelFlags = (travelFlags & ~pinMask) | (coastPin << pinShift);
}
static void holdCoast()
{
    if (!session || session->coastStep < 0) return;
    auto keep = [](maine::sim::Town& town, int side) {
        if (side < 0 || side > 2) return;
        town.authority = side;
        if (town.stability < 40) town.stability = 40;
    };
    if (session->coastStep >= 5) {
        const int winner = std::clamp(session->world.towns[4].authority, 0, 2);
        if (session->coastQuest == 2) {
            for (int i = 0; i < 4; ++i) keep(session->world.towns[i], (session->coastSides >> (i * 2)) & 3);
            keep(session->world.towns[4], winner);
        } else {
            for (auto& town : session->world.towns) keep(town, winner);
        }
        return;
    }
    for (int i = 0; i < session->coastStep && i < 4; ++i) {
        keep(session->world.towns[i], (session->coastSides >> (i * 2)) & 3);
    }
}
static void coastTally(int tally[3])
{
    tally[0] = tally[1] = tally[2] = 0;
    if (!session || session->coastStep <= 0) return;
    const int heard = session->coastStep >= 4 ? 4 : session->coastStep;
    for (int i = 0; i < heard; ++i) {
        const int side = (session->coastSides >> (i * 2)) & 3;
        if (side < 3) ++tally[side];
    }
}
static int coastBloc()
{
    int tally[3];
    coastTally(tally);
    for (int side = 0; side < 3; ++side) {
        if (tally[side] >= 3) return side;
    }
    return -1;
}
static int coastWinner()
{
    int tally[3];
    coastTally(tally);
    int best = 0;
    for (int side = 1; side < 3; ++side) {
        if (tally[side] > tally[best]) best = side;
    }
    int tied = 0;
    for (int side = 0; side < 3; ++side) {
        if (tally[side] == tally[best]) ++tied;
    }
    if (tied == 1) return best;
    if (tally[1] == tally[2]) return 2;
    return tally[1] > tally[2] ? 1 : 2;
}
static void closeCoast(int winner, int how, NativeServicePlayer& player)
{
    session->world.towns[4].authority = winner;
    session->world.towns[4].trust = std::min(100, session->world.towns[4].trust + (how == 1 ? 8 : 4));
    session->world.towns[4].stability = std::min(100, session->world.towns[4].stability + (how == 1 ? 10 : 2));
    session->coastQuest = how;
    session->coastStep = 5;
    session->coastTwist = -1;
    holdCoast();
    if (pinnedLead() == coastPin) travelFlags &= ~pinMask;
    player.awardXP(how == 2 ? 15 : 40);
    gameTimeAddSeconds(20 * 60);
}
static const char* coastChoose(int side)
{
    static char line[200];
    if (!session || session->coastStep < 0 || session->coastStep > 4) return "That argument is already over.";
    const int twist = coastTwistNow();
    int skill = skillGetValue(gDude, twistSkill(twist));
    if (session->dailyDay == session->world.day && session->dailyDone) skill = std::min(100, skill + 25);
    NativeServicePlayer player;
    bool pass = randomBetween(0, 99) < skill;
    if (!pass && twist == 1 && player.takeGood(276, 1)) pass = true;
    if (!pass) {
        if (twist == 0) return "The ice has the road and you can't read it. Come back when you can.";
        if (twist == 1) return "The tally's short. Talk nicer, or cover it with a bundle of scrap.";
        return "Nobody in the room believes you. They're still at each other's throats.";
    }
    if (session->coastStep < 4) {
        if (side < 0 || side > 2) return "Back the coast, the inland, or the north.";
        const int shift = session->coastStep * 2;
        session->coastSides = (session->coastSides & ~(3 << shift)) | (side << shift);
        auto& town = session->world.towns[coastStops[session->coastStep].town];
        town.authority = side;
        town.trust = std::min(100, town.trust + 4);
        town.stability = std::min(100, town.stability + (side == 0 ? 4 : 2));
        player.awardXP(20);
        const char* place = coastStops[session->coastStep].place;
        const char* next = coastStops[session->coastStep + 1].place;
        const char* who = coastStops[session->coastStep + 1].who;
        session->coastStep += 1;
        session->coastTwist = -1;
        holdCoast();
        pinCoast();
        gameTimeAddSeconds(15 * 60);
        int tally[3];
        coastTally(tally);
        snprintf(line, sizeof(line), "%s stands with %s. Coast %d, inland %d, north %d. Go to %s. Ask %s.", place, sideName(side), tally[0], tally[1], tally[2], next, who);
        return line;
    }
    const int bloc = coastBloc();
    const int winner = bloc >= 0 ? bloc : side;
    if (winner < 0 || winner > 2) return "Name the coast, the inland, or the north.";
    closeCoast(winner, bloc >= 0 ? 1 : 3, player);
    if (bloc >= 0) {
        if (winner == 1) return "Three towns agreed, which is a miracle. The inland holds the state.";
        if (winner == 2) return "Three towns agreed. The north holds it. Don't waste it.";
        return "Three towns agreed. The coast holds it. Don't start a fight about it.";
    }
    if (winner == 1) return "You forced it. The inland holds a state that wanted to stay split.";
    if (winner == 2) return "You forced it. The north holds a state that did not vote for them.";
    return "You forced it. The coast holds the mess, and nobody's buying you a drink.";
}
static const char* coastSplit()
{
    if (!session || session->coastStep != 4) return "It is too early to let the state split.";
    NativeServicePlayer player;
    const int winner = coastWinner();
    closeCoast(winner, 2, player);
    if (winner == 1) return "No union. The inland takes the scraps because the coast couldn't agree.";
    if (winner == 2) return "No union. The north takes it. The rest of you can freeze.";
    return "No union. The coast keeps the pieces. The state stays broken.";
}
static void refreshDaily()
{
    if (session->dailyDay != session->world.day) {
        session->dailyDay = session->world.day;
        session->dailyDone = 0;
    }
}
static const char* dailyLabel()
{
    if (!session || !coastMap(mapGetCurrentMap())) return nullptr;
    refreshDaily();
    const int open = (session->dailyDone & 1) == 0 ? session->world.day % 3 : (session->dailyDone & 2) == 0 ? (session->world.day + 1) % 3 : -1;
    if (open < 0) return nullptr;
    static char label[80];
    const char* name = open == 0 ? "Haul cordwood" : open == 2 ? "Fix the shutter" : "Find the short crate";
    const char* skill = open == 0 ? "Outdoorsman" : open == 2 ? "Repair" : "Barter";
    const int value = skillGetValue(gDude, open == 0 ? SKILL_OUTDOORSMAN : open == 2 ? SKILL_REPAIR : SKILL_BARTER);
    snprintf(label, sizeof(label), "[%s %d] %s.", skill, value, name);
    return label;
}
static const char* coastQuestion(int step)
{
    switch (step) {
    case 0: return maine::story::beat("coast", 0)->say;
    case 1: return maine::story::beat("coast", 1)->say;
    case 2: return maine::story::beat("coast", 2)->say;
    case 3: return maine::story::beat("coast", 3)->say;
    default: return maine::story::beat("coast", 4)->say;
    }
}
static const char* coastArrival(char* buf, size_t n)
{
    if (!session || !buf || n < 8) return nullptr;
    const CoastStop* here = coastStopOnMap(mapGetCurrentMap());
    if (!here) return nullptr;
    const int index = static_cast<int>(here - coastStops);
    if (session->coastStep == 0 && deliveryState() == DeliveryNew && index == 0) {
        snprintf(buf, n, "%s", maine::story::beat("delivery", 0)->say);
        return buf;
    }
    if (session->coastStep == 4 && index == 4 && (shipmentState() == FindLedger || shipmentState() == Report)) {
        snprintf(buf, n, "%s", maine::story::beat("shipment", shipmentState() == FindLedger ? 1 : 2)->say);
        return buf;
    }
    if (session->coastStep >= 5) {
        snprintf(buf, n, "%s", maine::integration::chapterObjective(*session));
        return buf;
    }
    if (session->coastStep < 0 || session->coastStep > 4) return nullptr;
    if (index > session->coastStep) {
        snprintf(buf, n, "%s will not vote until %s answers.", here->place, coastStops[session->coastStep].place);
        return buf;
    }
    if (index < session->coastStep) {
        const int side = (session->coastSides >> (index * 2)) & 3;
        snprintf(buf, n, "%s already backed %s. The argument is in %s now.", here->place, sideName(side > 2 ? 0 : side), coastStops[session->coastStep].place);
        return buf;
    }
    int tally[3];
    coastTally(tally);
    if (session->coastStep == 0) {
        snprintf(buf, n, "%s", coastQuestion(0));
    } else {
        snprintf(buf, n, "%s Coast %d, inland %d, north %d.", coastQuestion(session->coastStep), tally[0], tally[1], tally[2]);
    }
    return buf;
}
static bool harmonyHere()
{
    const int map = mapGetCurrentMap();
    return map == 152 || map == 157;
}
static const char* justinAsk(int step)
{
    const auto* line = maine::story::beat("harmony", step);
    return line && line->say ? line->say : "Justin has nothing more to say.";
}
static const char* justinJournal()
{
    if (!session) return "Harmony. Justin has not started.";
    if (session->justinStep >= 0 && session->justinStep <= 4) {
        const auto* line = maine::story::beat("harmony", session->justinStep);
        return line && line->journal ? line->journal : "Harmony. Justin has not chosen.";
    }
    if (session->justinStep == 5) {
        switch (session->justinChoice) {
        case 1: return "Justin cut a deal. The farm stays. He owes the raiders, and he knows it.";
        case 2: return "Justin kept the farm out of it. Harmony can bleed without him.";
        default: return "Justin stands with Harmony. If the raids come, he's in the yard.";
        }
    }
    return "Harmony. Justin has not started.";
}
static const char* arcJournal()
{
    if (!session) return "Who holds the state is still open.";
    if (session->coastStep == 0 && deliveryState() == DeliveryNew) return maine::story::beat("delivery", 0)->journal;
    if (session->coastStep == 4 && (shipmentState() == FindLedger || shipmentState() == Report))
        return maine::story::beat("shipment", shipmentState() == FindLedger ? 1 : 2)->journal;
    return maine::integration::chapterObjective(*session);
}
static void pinJustin()
{
    const unsigned pin = pinnedLead();
    if (pin == 0 || pin == justinPin) travelFlags = (travelFlags & ~pinMask) | (justinPin << pinShift);
}
static const char* justinAdvance(int choice)
{
    if (!session || !harmonyHere() || session->justinStep != 4) return justinAsk(session ? session->justinStep : 0);
    if (choice < 0 || choice > 2) return "Stand with them, cut a deal, or keep the farm the hell out of it.";
    session->justinChoice = choice;
    session->justinStep = 5;
    auto& town = session->world.towns[4];
    town.trust = std::min(100, town.trust + (choice == 2 ? 2 : 6));
    town.stability = std::min(100, town.stability + (choice == 0 ? 8 : choice == 1 ? 4 : 0));
    NativeServicePlayer player;
    player.awardXP(30);
    gameTimeAddSeconds(20 * 60);
    if (pinnedLead() == justinPin) travelFlags &= ~pinMask;
    return justinJournal();
}
static const char* justinChore()
{
    if (!session || !harmonyHere() || session->justinStep < 0 || session->justinStep > 3) return justinAsk(session ? session->justinStep : 0);
    const int step = session->justinStep;
    const int skill = step >= 2 ? SKILL_REPAIR : SKILL_OUTDOORSMAN;
    if (randomBetween(0, 99) >= skillGetValue(gDude, skill)) {
        return step == 0 ? maine::story::beat("harmony", 0)->miss
            : step == 1 ? maine::story::beat("harmony", 1)->miss
            : step == 2 ? maine::story::beat("harmony", 2)->miss
            : maine::story::beat("harmony", 3)->miss;
    }
    session->justinStep = step + 1;
    auto& town = session->world.towns[4];
    town.trust = std::min(100, town.trust + 1);
    NativeServicePlayer player;
    player.giveGood(276, 1);
    player.awardXP(10);
    gameTimeAddSeconds(15 * 60);
    return justinAsk(session->justinStep);
}
static const char* dailyWork()
{
    static char line[120];
    if (!session || !coastMap(mapGetCurrentMap())) return "That work is on the coast.";
    refreshDaily();
    const int slot = (session->dailyDone & 1) == 0 ? 0 : (session->dailyDone & 2) == 0 ? 1 : -1;
    if (slot < 0) return "Nothing left on the coast today.";
    const int kind = (session->world.day + slot) % 3;
    const int skill = kind == 0 ? SKILL_OUTDOORSMAN : kind == 2 ? SKILL_REPAIR : SKILL_BARTER;
    if (randomBetween(0, 99) >= skillGetValue(gDude, skill)) {
        return kind == 0 ? "The cordwood was under the ice. You came back with nothing and cold hands."
            : kind == 2 ? "The shutter won. Come back when your hands know what they're doing."
            : "You couldn't find the short crate. The tally stays a joke.";
    }
    NativeServicePlayer player;
    if (!player.giveGood(276, 1)) return "Job's done. You've got no room for the scrap. That's on you.";
    session->dailyDone |= 1 << slot;
    if (session->region >= 0 && session->region < 5) {
        auto& town = session->world.towns[session->region];
        town.trust = std::min(100, town.trust + 1);
    }
    player.awardXP(8);
    gameTimeAddSeconds(10 * 60);
    snprintf(line, sizeof(line), "Done. One bundle of scrap, and the town saw you do the work.");
    return line;
}

int maineOpenDialogue(Object* npc, const char* greeting)
{
    if (!npc || !greeting || !gDude || isInCombat() || !session || clockError) return 0;
    if (screenGetWidth() < 600 || screenGetHeight() < 360) return 0;
    int oldFont = fontGetCurrent();
    fontSetCurrent(101);
    bool hidden = cursorIsHidden();
    if (hidden) mouseShowCursor();
    const char* answer = greeting;
    char storyGreet[240];
    if (const char* arrived = coastArrival(storyGreet, sizeof(storyGreet))) answer = arrived;
    bool done = false;
    int result = 1;
    int mode = 0;
    if (coastSpeaker(npc)) {
        mode = 1;
        pinCoast();
    } else if (harmonyHere() && session->justinStep < 5) {
        mode = 2;
        pinJustin();
        answer = justinAsk(session->justinStep);
    }
    while (!done && !_game_user_wants_to_quit) {
        maineUpdate();
        if (clockError) break;
        const int hour = gameTimeGetHour();
        const bool night = !::maine::town_life::open(hour);
        const bool merchant = maineStockTrader(npc);
        const bool sneaking = dudeIsSneaking();
        char speech[80], work[80], outdoors[80], repair[80], quiet[88], trade[64], stateLine[96], coastLine[96], sideCoast[80], sideInland[80], sideNorth[80], justinLine[96], choreLine[96];
        snprintf(speech, sizeof(speech), "[Speech %d] What's the town short on?", skillGetValue(gDude, SKILL_SPEECH));
        snprintf(work, sizeof(work), "[Barter %d] I'll take a day's work.", skillGetValue(gDude, SKILL_BARTER));
        snprintf(outdoors, sizeof(outdoors), "[Outdoorsman %d] Where's worth searching?", skillGetValue(gDude, SKILL_OUTDOORSMAN));
        snprintf(repair, sizeof(repair), "[Repair %d] Anything around here broken?", skillGetValue(gDude, SKILL_REPAIR));
        snprintf(quiet, sizeof(quiet), "[Lockpick %d] The cache, while they're looking away.", skillGetValue(gDude, SKILL_LOCKPICK));
        snprintf(trade, sizeof(trade), "%s", night ? "Trade. If you're still open." : "Let's trade.");
        const char* labels[10];
        int id[10];
        int count = 0;
        if (mode == 2 && harmonyHere() && session->justinStep >= 0 && session->justinStep < 4) {
            const int skill = session->justinStep >= 2 ? SKILL_REPAIR : SKILL_OUTDOORSMAN;
            const char* verb = session->justinStep == 0 ? "Haul the wood in."
                : session->justinStep == 1 ? "Find the goose."
                : session->justinStep == 2 ? "Free the bike chain."
                : "Find the radio tube.";
            snprintf(choreLine, sizeof(choreLine), "[%s %d] %s", skill == SKILL_REPAIR ? "Repair" : "Outdoorsman", skillGetValue(gDude, skill), verb);
            labels[count] = choreLine; id[count] = 23; ++count;
            labels[count] = "Not now."; id[count] = 21; ++count;
        } else if (mode == 2 && harmonyHere() && session->justinStep == 4) {
            labels[count] = "Stand with Harmony."; id[count] = 18; ++count;
            labels[count] = "Make a deal."; id[count] = 19; ++count;
            labels[count] = "Keep the farm out of it."; id[count] = 20; ++count;
            labels[count] = "Not now.";
            id[count] = 21;
            ++count;
        } else if (mode == 1 && coastSpeaker(npc)) {
            const int twist = coastTwistNow();
            const int value = skillGetValue(gDude, twistSkill(twist));
            if (session->coastStep >= 4) {
                const int bloc = coastBloc();
                if (bloc >= 0) {
                    snprintf(stateLine, sizeof(stateLine), "[%s %d] Confirm the union.", twistWord(twist), value);
                    labels[count] = stateLine;
                    id[count] = 14;
                    ++count;
                } else {
                    snprintf(sideCoast, sizeof(sideCoast), "[%s %d] Unify under the coast.", twistWord(twist), value);
                    snprintf(sideInland, sizeof(sideInland), "[%s %d] Unify under the inland.", twistWord(twist), value);
                    snprintf(sideNorth, sizeof(sideNorth), "[%s %d] Unify under the north.", twistWord(twist), value);
                    labels[count] = sideCoast; id[count] = 10; ++count;
                    labels[count] = sideInland; id[count] = 11; ++count;
                    labels[count] = sideNorth; id[count] = 12; ++count;
                    labels[count] = "Let the state split.";
                    id[count] = 15;
                    ++count;
                }
            } else {
                snprintf(sideCoast, sizeof(sideCoast), "[%s %d] The coast keeps it.", twistWord(twist), value);
                snprintf(sideInland, sizeof(sideInland), "[%s %d] The inland takes it.", twistWord(twist), value);
                snprintf(sideNorth, sizeof(sideNorth), "[%s %d] The north takes it.", twistWord(twist), value);
                labels[count] = sideCoast; id[count] = 10; ++count;
                labels[count] = sideInland; id[count] = 11; ++count;
                labels[count] = sideNorth; id[count] = 12; ++count;
            }
            labels[count] = "Not today.";
            id[count] = 13;
            ++count;
        } else {
            mode = 0;
            if (const auto* stop = coastSpeaker(npc)) {
                const int twist = coastTwistNow();
                pinCoast();
                snprintf(coastLine, sizeof(coastLine), "[%s %d] Who should hold the state, %s?", twistWord(twist), skillGetValue(gDude, twistSkill(twist)), stop->place);
                labels[count] = coastLine;
                id[count] = 8;
                ++count;
            }
            if (const char* job = dailyLabel()) {
                labels[count] = job;
                id[count] = 9;
                ++count;
            }
            if (harmonyHere() && session->justinStep >= 0 && session->justinStep <= 4) {
                pinJustin();
                snprintf(justinLine, sizeof(justinLine), "Justin, at the farm.");
                labels[count] = justinLine;
                id[count] = 16;
                ++count;
            } else if (harmonyHere() && session->justinStep >= 5) {
                labels[count] = "What Justin decided.";
                id[count] = 22;
                ++count;
            }
            labels[count] = speech; id[count] = 1; ++count;
            labels[count] = work; id[count] = 2; ++count;
            labels[count] = outdoors; id[count] = 3; ++count;
            labels[count] = repair; id[count] = 4; ++count;
            if (sneaking) { labels[count] = quiet; id[count] = 5; ++count; }
            if (merchant) { labels[count] = trade; id[count] = 6; ++count; }
            labels[count] = "Bye.";
            id[count] = 7;
            ++count;
        }
        int win = windowCreate((screenGetWidth() - 600) / 2, (screenGetHeight() - 360) / 2, 600, 360, _colorTable[0], WINDOW_MODAL | WINDOW_MOVE_ON_TOP);
        if (win < 0) { result = 0; break; }
        FieldPanel ui(win, 360);
        ui.line(8, "TALK");
        ui.line(36, answer);
        bool ok = true;
        for (int i = 0; i < count; ++i) ok &= ui.button({16, 64 + 28 * i, 568, 26}, 900 + i, labels[i]);
        windowRefresh(win);
        int pick = -1;
        while (ok && pick < 0 && !_game_user_wants_to_quit) {
            sharedFpsLimiter.mark();
            int key = inputGetInput();
            if (key >= 900 && key < 900 + count) pick = id[key - 900];
            else if (key == KEY_ESCAPE) pick = 7;
            renderPresent();
            sharedFpsLimiter.throttle();
        }
        windowDestroy(win);
        if (!ok) { result = 0; break; }
        auto fail = [&](int skill) { return randomBetween(0, 99) >= skill; };
        if (pick == 7 || pick == 13 || pick == 21) { mode = 0; if (pick == 7) done = true; }
        else if (pick == 16) { mode = 2; answer = justinAsk(session->justinStep); }
        else if (pick == 23) { answer = justinChore(); mode = session && session->justinStep < 5 ? 2 : 0; }
        else if (pick == 18 || pick == 19 || pick == 20) {
            answer = justinAdvance(pick - 18);
            mode = 0;
        } else if (pick == 22) answer = justinJournal();
        else if (pick == 8) {
            mode = 1;
            coastTwistNow();
            answer = session->coastStep >= 4
                ? (coastBloc() >= 0
                    ? "Three towns already agree, which never happens. Confirm it."
                    : "The towns split. Force a boss, or let the whole thing fall apart.")
                : coastQuestion(session->coastStep);
        } else if (pick == 9) answer = dailyWork();
        else if (pick == 15) answer = coastSplit();
        else if (pick == 10 || pick == 11 || pick == 12 || pick == 14) {
            answer = coastChoose(pick == 14 ? 0 : pick - 10);
            mode = session && session->coastStep < 5 && coastSpeaker(npc) ? 1 : 0;
        }
        else if (pick == 1) answer = fail(skillGetValue(gDude, SKILL_SPEECH)) ? "They shut you down. You didn't earn the rest of it." : maineServiceAction(9, 0);
        else if (pick == 2) {
            if (night) answer = "Come back between eight and six. Nobody hires in the dark.";
            else if (fail(skillGetValue(gDude, SKILL_BARTER))) answer = "They looked you over and decided you're more trouble than the scrap.";
            else answer = maineServiceAction(8, 0);
        } else if (pick == 3) answer = fail(skillGetValue(gDude, SKILL_OUTDOORSMAN)) ? "You'd get lost between the door and the tree line." : "Use a tree at the edge of town. What you find depends on whether you know anything.";
        else if (pick == 4) {
            if (fail(skillGetValue(gDude, SKILL_REPAIR))) answer = "Don't take that apart. You'll make it worse.";
            else if (mapGetCurrentMap() == 181 && !maineYorkWellRepaired()) answer = "The well's crank is shot. Fix it if you're actually useful.";
            else if (mapGetCurrentMap() == 181) answer = "Lamp by the well's still dark after dusk. It needs a repair, not a speech.";
            else answer = "Nothing here's worth fixing, and that includes the offer.";
        } else if (pick == 5) answer = !night ? "Too many eyes. Come back when the street's empty." : maineServiceAction(18, 0);
        else if (pick == 6) {
            if (!maineMerchantOpen(npc->pid)) answer = maineYorkMarketStatus(npc->pid) != nullptr ? maineYorkMarketStatus(npc->pid) : "Shop's closed. It trades from eight until six, and not for you right now.";
            else { result = 2; done = true; }
        }
    }
    if (hidden) mouseHideCursor();
    fontSetCurrent(oldFont);
    return result;
}
const char* maineStoryAction(int action,int faction){
    if(!gDude||isInCombat()||!session||clockError)return "Live story unavailable.";
    if(action<0||action>9)return "Invalid story action.";
    maineUpdate();if(clockError)return "Clock error; story unavailable.";
    NativeServicePlayer player; NativeCareerPlayer career;
    return maine::integration::storyAction(*session,player,career,static_cast<maine::integration::StoryAction>(action),faction);
}
void maineLiveStory(){
    if(isInCombat()||!gDude||!session||clockError||screenGetWidth()<600||screenGetHeight()<420)return;
    int oldFont=fontGetCurrent();fontSetCurrent(101);bool hidden=cursorIsHidden();if(hidden)mouseShowCursor();
    int faction=0;bool done=false;const char* message="Choose an assignment or shop action.";
    const char* names[]={"Civic","Trade","Independent"};
    const char* labels[]={"Where the story is","The coast road","Harmony farm","After the count","Not a second vote","Supply run","Buy shop (scrap)","Operate shop","Toggle automation","Collect goods"};
    while(!done&&!_game_user_wants_to_quit){
        maineUpdate();if(clockError)break;auto&r=*session;
        int win=windowCreate((screenGetWidth()-600)/2,(screenGetHeight()-420)/2,600,420,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);if(win<0)break;
        FieldPanel ui(win,420);auto line=[&](int y,const char* t){ui.line(y,t);};char b[200];
        line(8,"MAINE FIELD JOURNAL  /  STORY & BUSINESS");
        snprintf(b,sizeof(b),"%s | Day %d | Trade in goods",r.region==0?"York":r.region==4?"Harmony":"Unmapped area",r.world.day);line(30,b);
        snprintf(b,sizeof(b),"Background: %s | Introduction: %s",maine::backgrounds[r.world.background],r.introDone?"complete":"pending");line(52,b);
        snprintf(b,sizeof(b),"Story: %s | Harmony: %s",r.coastStep>=5?"counted":"on the road",r.justinStep>=5?"chosen":"open");line(74,b);
        if(r.region>=0){int i=r.region;snprintf(b,sizeof(b),"Shop %s | Automation %s | Revenue %d | Stock %d",r.shop[i]?"owned":"none",r.shopAuto[i]?"on":"off",r.shopBalance[i],r.world.towns[i].stock);line(96,b);}
        snprintf(b,sizeof(b),"Selected faction: %s | Reputation %d",names[faction],r.reputation[faction]);line(118,b);line(140,message);
        bool ok=true;for(int i=0;i<10;i++)ok &= ui.button(maine::field_ui::storyRow(i),810+i,labels[i]);
        for(int i=0;i<3;i++)ok &= ui.button({10+i*190,335,174,23},825+i,names[i],faction==i);
        ok &= ui.button({450,388,138,27},829,"Close");
        line(365,arcJournal());windowRefresh(win);bool refresh=false;
        while(ok&&!refresh&&!done&&!_game_user_wants_to_quit){sharedFpsLimiter.mark();int key=inputGetInput();if(key>=810&&key<820){message=maineStoryAction(key-810,faction);refresh=true;}else if(key>=825&&key<828){faction=key-825;refresh=true;}else if(key==829||key==KEY_ESCAPE)done=true;renderPresent();sharedFpsLimiter.throttle();}
        windowDestroy(win);if(!ok){debugPrint("Maine: background button creation failed.\n");showMesageBox("Could not create character background controls.");done=true;}
    }
    if(hidden)mouseHideCursor();fontSetCurrent(oldFont);
}
void maineLiveServices(){
    if(isInCombat()||!gDude||!session||clockError||screenGetWidth()<600||screenGetHeight()<420)return;
    int oldFont=fontGetCurrent();fontSetCurrent(101);bool hidden=cursorIsHidden();if(hidden)mouseShowCursor();
    int faction=0;bool done=false;const char* message="Select a live service. Pay with goods, not cash.";
    const char* names[]={"Civic","Trade","Independent"};
    const char* labels[]={"Toggle survival","Meal (jerky)","Water (scrap)","Rest at lodging","Rent (beans)","House (scrap)","Lift jerky","Lift scrap","Supply job","Talk to contact","Join faction","Leave faction","Community labor","Power (parts)","Clinic (bandages)","Skill project","Forage (snow)","Field aid","Open cache","Wager goods"};
    while(!done&&!_game_user_wants_to_quit){
        maineUpdate();if(clockError)break;auto&r=*session;
        int win=windowCreate((screenGetWidth()-600)/2,(screenGetHeight()-420)/2,600,420,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);if(win<0)break;
        FieldPanel ui(win,420);auto line=[&](int y,const char* t){ui.line(y,t);};char b[200];
        line(8,"MAINE FIELD JOURNAL  /  REGIONAL SERVICES");
        snprintf(b,sizeof(b),"Day %d | Goods only | Survival %s",r.world.day,r.survival?"on":"paused");line(30,b);
        snprintf(b,sizeof(b),"Needs: Hunger %d%% | Thirst %d%% | Cold %d%% | Fatigue %d%%",r.needs[0],r.needs[1],r.needs[2],r.needs[3]);line(52,b);
        if(r.region>=0){auto&t=r.world.towns[r.region];snprintf(b,sizeof(b),"%s | Stock %d | Meal jerky, water scrap | Power %s",r.region==0?"York":"Harmony",t.stock,t.power?"on":"off");line(74,b);snprintf(b,sizeof(b),"Trust %d | Stability %d | Lodging %s | Snow %d%%",t.trust,t.stability,r.house[r.region]?"owned":r.rentUntil[r.region]>r.world.day?"rented":"none",r.world.snow[r.region]);line(96,b);}else line(74,"Unmapped area: travel to York or Harmony for services.");
        snprintf(b,sizeof(b),"Selected faction: %s | Member %s | Reputation %d",names[faction],r.membership[faction]?"yes":"no",r.reputation[faction]);line(118,b);line(140,message);
        bool ok=true;for(int i=0;i<20;i++)ok &= ui.button(maine::field_ui::serviceRow(i),780+i,labels[i]);
        ok &= ui.button(maine::field_ui::serviceRow(20),806,"CR-V (gas)");
        for(int i=0;i<3;i++)ok &= ui.button({10+i*190,340,174,22},800+i,names[i],faction==i);
        ok &= ui.button({450,388,138,27},804,"Close");
        ok &= ui.button({10,388,250,27},805,"Story and business");
        line(366,"Needs tracked; no native health penalty yet.");windowRefresh(win);bool refresh=false,story=false;
        while(ok&&!refresh&&!done&&!_game_user_wants_to_quit){sharedFpsLimiter.mark();int key=inputGetInput();if(key>=780&&key<800){message=maineServiceAction(key-780,faction);refresh=true;}else if(key==806){message=maineClaimCrv();refresh=true;}else if(key>=800&&key<803){faction=key-800;refresh=true;}else if(key==805){story=true;done=true;}else if(key==804||key==KEY_ESCAPE)done=true;renderPresent();sharedFpsLimiter.throttle();}
        windowDestroy(win);if(!ok){debugPrint("Maine: background button creation failed.\n");showMesageBox("Could not create character background controls.");done=true;}if(story)maineLiveStory();
    }
    if(hidden)mouseHideCursor();fontSetCurrent(oldFont);
}
// Preview-only until the native item prototypes and recovery lifecycle are verified.
static void maineCraftingPreview(){
    if(isInCombat()||!gDude||!session||clockError||screenGetWidth()<600||screenGetHeight()<420)return;
    int win=windowCreate((screenGetWidth()-600)/2,(screenGetHeight()-420)/2,600,420,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);
    if(win<0)return;
    FieldPanel ui(win,420);
    ui.line(8,"MAINE FIELD JOURNAL / CRAFTING PREVIEW");
    ui.line(38,"Recipes are not enabled until native item data is verified.");
    const char* names[]={"Bread","Stew","Cloth coat","Wooden crate","Repair kit","Bandage"};
    for(int i=0;i<6;++i){ui.button({12,70+i*43,270,32},-1,names[i],false,false);ui.text(300,78+i*43,280,"Item data pending");}
    bool ok=ui.button({450,380,138,27},839,"Close");
    windowRefresh(win);
    while(ok&&!_game_user_wants_to_quit){sharedFpsLimiter.mark();int key=inputGetInput();if(key==839||key==KEY_ESCAPE)break;renderPresent();sharedFpsLimiter.throttle();}
    windowDestroy(win);
}
void maineLiveCareers(){
    if(isInCombat()||!gDude)return;
    maineUpdate();if(!session||clockError){maineStatus();maineTestLab();return;}
    if(screenGetWidth()<600||screenGetHeight()<420){maineStatus();return;}
    int oldFont=fontGetCurrent();fontSetCurrent(101);bool hidden=cursorIsHidden();if(hidden)mouseShowCursor();
    int job=session->world.primary;const char* message="Choose a profession or action.";bool done=false;
    while(!done&&!_game_user_wants_to_quit){
        int win=windowCreate((screenGetWidth()-600)/2,(screenGetHeight()-420)/2,600,420,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);
        if(win<0)break;
        FieldPanel ui(win,420);auto line=[&](int y,const char* t){ui.line(y,t);};
        auto& r=*session;auto& p=r.world.professions[job];NativeCareerPlayer player;char b[200];
        line(8,"MAINE FIELD JOURNAL  /  CAREER RECORD");
        snprintf(b,sizeof(b),"%s | %s | Day %d | Skill points %d",maine::backgrounds[r.world.background],r.region==0?"York":r.region==4?"Harmony":"Unmapped area",r.world.day,pcGetStat(PC_STAT_UNSPENT_SKILL_POINTS));line(30,b);
        snprintf(b,sizeof(b),"%s | Rank %d | Practice %d | Lessons %d | Apprenticeship %s",maine::professions[job],p.rank,p.practice,p.lessons,p.apprentice?"yes":"no");line(52,b);
        const char* trained=job==1?"Doctor":job==2?"Science":maine::lab::skillNames[maine::content::professionSkill[job]];
        int shown=player.skillForJob(job);
        int example=(job==1||job==2)?std::clamp(shown,5,95):maine::integration::careerChance(r,player,job);
        snprintf(b,sizeof(b),"%s %d%% | Example check %d%% | Personality %s",trained,shown,example,std::array<const char*,3>{"Diplomatic","Practical","Curious"}[r.world.personality]);line(74,b);
        line(96,message);line(118,"Lessons spend native skill points; practice is once daily per profession.");
        bool ok=true;for(int i=0;i<12;i++)ok &= ui.button(maine::field_ui::careerRow(i),740+i,maine::professions[i],job==i);
        const char* labels[]={"Enroll","Apprenticeship","Practice","Skill lesson","Promote","Personality"};
        for(int i=0;i<6;i++)ok &= ui.button(maine::field_ui::careerAction(i),760+i,labels[i]);
        ok &= ui.button({10,380,174,27},766,"Test lab");
        ok &= ui.button({190,380,120,27},768,"Live services");
        ok &= ui.button({320,380,120,27},769,"Crafting");
        ok &= ui.button({450,380,138,27},767,"Close");
        windowRefresh(win);bool refresh=false,lab=false,services=false,crafting=false;
        while(ok&&!refresh&&!done&&!_game_user_wants_to_quit){sharedFpsLimiter.mark();int key=inputGetInput();
            if(key>=740&&key<752){job=key-740;refresh=true;}
            else if(key>=760&&key<766){message=maineCareerAction(job,key-760);refresh=true;}
            else if(key==766){lab=true;done=true;}
            else if(key==768){services=true;done=true;}
            else if(key==769){crafting=true;refresh=true;}
            else if(key==767||key==KEY_ESCAPE)done=true;
            renderPresent();sharedFpsLimiter.throttle();}
        windowDestroy(win);if(!ok){debugPrint("Maine: background button creation failed.\n");showMesageBox("Could not create character background controls.");done=true;}if(lab)maineTestLab();if(services)maineLiveServices();if(crafting&&ok)maineCraftingPreview();
    }
    if(hidden)mouseHideCursor();fontSetCurrent(oldFont);
}
// Test lab uses a separate state, never copies rewards or time into the native player.
void maineTestLab(){
    if(isInCombat())return;
    if(!testLab)testLab.emplace(session?session->world.background:origin,session?session->world.primary:profession);
    auto& lab=*testLab; int oldFont=fontGetCurrent();fontSetCurrent(101);
    if(screenGetWidth()<600||screenGetHeight()<420){fontSetCurrent(oldFont);maineStatus();return;}
    bool hidden=cursorIsHidden();if(hidden)mouseShowCursor();
    int page=0;bool done=false;
    while(!done&&!_game_user_wants_to_quit){
        int win=windowCreate((screenGetWidth()-600)/2,(screenGetHeight()-420)/2,600,420,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);
        if(win<0)break;
        FieldPanel ui(win,420);auto line=[&](int y,const char* t){ui.line(y,t);};
        line(8,"MAINE FIELD JOURNAL  /  TEST LAB (SANDBOX)");
        line(32,maine::lab::pages[page]);
        bool ok=true;
        for(int i=0;i<8;i++)ok &= ui.button({10+(i/4)*290,190+(i%4)*36,270,30},710+i,maine::lab::commands[page][i]);
        ok &= ui.button({10,350,130,25},720,"Previous");
        ok &= ui.button({150,350,130,25},721,"Next page");
        ok &= ui.button({300,350,130,25},722,"Close");
        ok &= ui.button({450,350,130,25},723,"Reset lab");
        auto& s=lab.state;auto& t=s.towns[s.place];auto& p=s.professions[lab.selected];char b[180];
        snprintf(b,sizeof(b),"%s | Day %d %02d:00 | Credits %d | XP %d | HP %d",maine::lab::regions[s.place],s.day,s.hour,s.cash,s.xp,s.health);line(49,b);
        snprintf(b,sizeof(b),"Food %d Water %d | Needs H%d T%d C%d F%d | Bank %d",s.food,s.water,s.needs[0]/40,s.needs[1]/40,s.needs[2]/40,s.needs[3]/40,s.bank);line(68,b);
        snprintf(b,sizeof(b),"%s: rank %d, practice %d, lessons %d | %s %d%%",maine::professions[lab.selected],p.rank,p.practice,p.lessons,maine::lab::skillNames[maine::content::professionSkill[lab.selected]],s.skills[maine::content::professionSkill[lab.selected]]);line(87,b);
        snprintf(b,sizeof(b),"Stock %d | Pop %d | Snow %d%% | Power %s | Trust %d | Wildlife %d",t.stock,t.population,s.snow[s.place],maine::sim::powered(s,s.place)?"yes":"no",t.trust,s.wildlife[s.place]);line(106,b);
        snprintf(b,sizeof(b),"Intro %d | Passage %d | Council %d | Faction %d | %s | Roll %d",s.intro,s.pass,s.ending,lab.faction+1,lab.labor?"Labor":"Skill",lab.roll);line(125,b);
        if(page==3||page==4){
            snprintf(b,sizeof(b),"Business %d / Auto %d / Worker %d | Member %d | Trade shipments %d",t.business,t.automate,t.worker,s.members[lab.faction],s.shipments);line(145,b);
        }else if(page==0){
            auto chance=maine::rules::chance(maine::sim::snapshot(s),static_cast<maine::rules::Skill>(maine::content::professionSkill[lab.selected]),55);
            snprintf(b,sizeof(b),"Skill check %d%% | Level %d | Personality %d | Specialty %d",chance,maine::rules::level(s.xp),s.personality,s.specialization);line(145,b);
        }else if(page==1){snprintf(b,sizeof(b),"Survival difficulty x%.1f | Middle layer %s | Supply price %d",s.difficulty2/2.0,s.layers[1]?"on":"off",maine::rules::supplyPrice(t.stock));line(145,b);}
        line(165,lab.message.c_str());
        // Native map and extension values are observation only.
        maineUpdate();
        if(session&&!clockError){auto&r=*session;snprintf(b,sizeof(b),"LIVE: map %d | day %d | native region %d | shipments %d",mapGetCurrentMap(),r.world.day,r.region,r.world.shipments);line(378,b);
            if(r.region>=0){const auto&t=r.world.towns[r.region];snprintf(b,sizeof(b),"LIVE: snow %d%% | supplies %d | population %d | stability %d",r.world.snow[r.region],t.stock,t.population,t.stability);line(397,b);}
        }else line(397,"LIVE: regional extension unavailable (sandbox still works)");
        windowRefresh(win);
        bool refresh=false;
        while(ok&&!refresh&&!done&&!_game_user_wants_to_quit){
            sharedFpsLimiter.mark();int key=inputGetInput();
            if(key>=710&&key<718){lab.execute(page,key-710);refresh=true;}
            else if(key==720){page=(page+5)%6;refresh=true;}
            else if(key==721){page=(page+1)%6;refresh=true;}
            else if(key==722||key==KEY_ESCAPE)done=true;
            else if(key==723){lab=maine::lab::Lab(session?session->world.background:origin,session?session->world.primary:profession);refresh=true;}
            renderPresent();sharedFpsLimiter.throttle();
        }
        windowDestroy(win);if(!ok){debugPrint("Maine: background button creation failed.\n");showMesageBox("Could not create character background controls.");done=true;}
    }
    if(hidden)mouseHideCursor();fontSetCurrent(oldFont);
}

}
