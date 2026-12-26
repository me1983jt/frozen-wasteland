#pragma once
#include "../db.h"
namespace fallout { bool maineChooseOrigin(); void maineNewGame(); void maineReset(); void maineUpdate(); bool maineWriteSave(File* stream); void maineReadSave(File* stream); void maineStatus(); void maineTestLab(); void maineLiveCareers(); void maineLiveServices(); void maineLiveStory(); const char* maineStoryAction(int action,int faction); const char* maineServiceAction(int action,int faction); const char* maineCareerAction(int job,int action); }

namespace fallout { struct Object; bool maineWalked(int tile, int elevation); int mainePreviousDistrict(); void maineRecordLead(int pid, bool quiet = false); const char* maineWorldQuestLabel(Object* npc); const char* maineWorldQuestTurn(Object* npc); void maineTravelJournal(); const char* mainePinnedDestination(); bool maineExitMatchesPin(int map); bool maineStockTrader(Object* trader); int maineOpenDialogue(Object* npc, const char* greeting); }

namespace fallout { void maineSetCompanionFollow(Object* actor, bool follow); const char* maineCompanionTravelOrder(const Object* actor); void maineUpdateCompanions(); }

namespace fallout { const char* maineCompanionTravelBadge(const Object* actor); }

namespace fallout { bool maineInspectDeliveryProp(Object* target, void (*notify)(char*)); }

namespace fallout {
inline constexpr int yorkWellTile = 20702;
inline constexpr int yorkStreetlampTile = 20508;
bool maineIsYorkWell(Object* object);
bool maineYorkWellRepaired();
bool maineIsYorkStreetlamp(Object* object);
bool maineYorkLampLit();
bool maineMerchantOpen(int pid);
bool maineIsForageSpot(Object* object);
const char* maineYorkMarketStatus(int pid);
const char* maineYorkRecoveryDescription(Object* object);
bool maineUseYorkRecovery(Object* user, Object* target);
bool maineUseForage(Object* user, Object* target);
bool maineUseWork(Object* user, Object* target);
const char* maineForageDescription(Object* object);
void maineRoadWear(bool inCar);
}

namespace fallout {
int maineTownCount();
const char* maineTownName(int index);
int maineTownTrust(int index);
}
