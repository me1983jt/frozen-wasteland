#pragma once
#include "../db.h"
namespace fallout { bool maineChooseOrigin(); void maineNewGame(); void maineReset(); void maineUpdate(); bool maineWriteSave(File* stream); void maineReadSave(File* stream); void maineStatus(); void maineTestLab(); void maineLiveCareers(); void maineLiveServices(); void maineLiveStory(); const char* maineStoryAction(int action,int faction); const char* maineServiceAction(int action,int faction); const char* maineCareerAction(int job,int action); }

namespace fallout { struct Object; bool maineWalked(int tile, int elevation); int mainePreviousDistrict(); void maineRecordLead(int pid); void maineTravelJournal(); const char* mainePinnedDestination(); bool maineExitMatchesPin(int map); bool maineStockTrader(Object* trader); }

namespace fallout { void maineSetCompanionFollow(Object* actor, bool follow); const char* maineCompanionTravelOrder(const Object* actor); void maineUpdateCompanions(); }

namespace fallout { const char* maineCompanionTravelBadge(const Object* actor); }

namespace fallout { bool maineInspectDeliveryProp(Object* target, void (*notify)(char*)); }

namespace fallout {
inline constexpr int yorkWellTile = 20702;
bool maineIsYorkWell(Object* object);
bool maineYorkWellRepaired();
bool maineIsYorkStreetlamp(Object* object);
const char* maineYorkMarketStatus(int pid);
const char* maineYorkRecoveryDescription(Object* object);
bool maineUseYorkRecovery(Object* user, Object* target);
}
