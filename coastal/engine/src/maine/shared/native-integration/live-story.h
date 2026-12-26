#pragma once
#include "live-services.h"
#include "live-careers.h"
#include <cstdio>
namespace maine::integration {
// Derived from existing schema-4 progress; no extra save fields or rewards.
inline const char* chapterObjective(const Runtime& r){
 static char line[180];
 int tally[3] = {};
 const int heard = r.coastStep < 0 ? 0 : r.coastStep > 4 ? 4 : r.coastStep;
 for (int i = 0; i < heard; ++i) {
  const int side = (r.coastSides >> (i * 2)) & 3;
  if (side < 3) ++tally[side];
 }
 switch(r.coastStep){
 case 0:return "Who holds the state. York is first: who keeps the harbors. Ask Avery Ames, or anyone in town.";
 case 1:
  snprintf(line, sizeof(line), "Wells and Ogunquit hold the beach road. Coast %d, inland %d, north %d. Ask Drew Lane, or anyone there.", tally[0], tally[1], tally[2]);
  return line;
 case 2:
  snprintf(line, sizeof(line), "Biddeford's mill spins for one. Coast %d, inland %d, north %d. Ask Riley Jones, or anyone at the mill.", tally[0], tally[1], tally[2]);
  return line;
 case 3:
  snprintf(line, sizeof(line), "Old Orchard is the last beach. Coast %d, inland %d, north %d. Ask Cameron Norton, or anyone on the boardwalk.", tally[0], tally[1], tally[2]);
  return line;
 case 4:
  snprintf(line, sizeof(line), "Portland counts. Coast %d, inland %d, north %d. Three makes a union. Force one, or let the state split.", tally[0], tally[1], tally[2]);
  return line;
 default:
  switch(r.coastQuest){
  case 1:
   switch(r.world.towns[4].authority){
   case 1:return "Unified. The inland holds the state because the towns agreed.";
   case 2:return "Unified. The north holds the state because the towns agreed.";
   default:return "Unified. The coast holds the state, and the bickering stopped.";
   }
  case 3:
   switch(r.world.towns[4].authority){
   case 1:return "Unified by bargain. The inland holds a state that did not agree.";
   case 2:return "Unified by bargain. The north holds a state that did not agree.";
   default:return "Unified by bargain. The coast holds it, and the towns are still angry.";
   }
  default:
   switch(r.world.towns[4].authority){
   case 1:return "Not unified. The inland took the state because the coast split.";
   case 2:return "Not unified. The north took the state because the coast split.";
   default:return "Not unified. The coast kept the pieces, and the state stayed broken.";
   }
  }
 }
}
enum class StoryAction { Intro, YorkSkill, YorkLabor, CouncilSkill, CouncilLabor, Post, BuyShop, OperateShop, AutomateShop, CollectShop };
inline const char* storyAction(Runtime& r,ServicePlayer& p,CareerPlayer& career,StoryAction action,int faction){
 if(r.region!=0&&r.region!=4)return "Available in York or Harmony.";
 if(faction<0||faction>2)return "Invalid faction.";
 int i=r.region,d=r.world.day;auto& t=r.world.towns[i];
 auto rep=[&](int n){r.reputation[faction]=std::min(1000000,r.reputation[faction]+n);};
 auto ready=[&](){return !r.survival||*std::max_element(r.needs.begin(),r.needs.end())<90;};
 auto effort=[&](){if(r.survival)r.needs[3]=std::min(100,r.needs[3]+8);};
 switch(action){
 case StoryAction::Intro:
  if(i!=0||r.introDone)return "Introduction already completed or not in York.";
  if(!ready())return "Recover before accepting work.";
  r.introDone=1;t.trust=std::min(100,t.trust+4);p.awardXP(15);effort();return "Background introduction completed.";
 case StoryAction::YorkSkill:case StoryAction::YorkLabor:
  if(i!=0||!r.introDone||r.yorkAgreement>=0)return "Complete the York introduction first; agreement is one-time.";
  if(!ready())return "Recover before accepting work.";
  if(r.storyAttemptDay==d)return "York assignment already attempted today.";
  r.storyAttemptDay=d;effort();
  if(action==StoryAction::YorkSkill&&p.roll()>=nativeChance(r,career,std::array<int,3>{1,2,0}[faction],55))return "York skill check failed. Try labor another day.";
  r.yorkAgreement=faction;rep(3);t.trust=std::min(100,t.trust+4);p.awardXP(22);return "York agreement recorded; travel normally to Harmony.";
 case StoryAction::CouncilSkill:case StoryAction::CouncilLabor:
  if(i!=4||r.yorkAgreement<0||r.councilEnding>=0)return "York agreement and Harmony arrival required; council is one-time.";
  if(!ready())return "Recover before accepting work.";
  if(r.councilAttemptDay==d)return "Council assignment already attempted today.";
  r.councilAttemptDay=d;effort();
  if(action==StoryAction::CouncilSkill&&p.roll()>=nativeChance(r,career,std::array<int,3>{1,2,0}[faction],60))return "Council skill check failed. Try labor another day.";
  r.councilEnding=faction;rep(5);t.stability=std::min(100,t.stability+8);p.awardXP(40);return "Harmony council agreement recorded. Chapter complete.";
 case StoryAction::Post:
  if(i!=4||r.councilEnding<0)return "Finish the council agreement first.";
  if(!ready()||r.postDay==d||t.stock>98)return "Post-story job unavailable today.";
  if(!p.giveGood(276,2))return "Could not pay the scrap.";
  r.postDay=d;t.stock+=2;p.awardXP(8);effort();return "Harmony supply assignment paid in scrap.";
 case StoryAction::BuyShop:
  if(r.shop[i])return "Shop already owned here.";
  if(t.trust<8)return "Build local trust to 8 first.";
  if(!p.takeGood(276,4))return "The shop costs four bundles of scrap.";
  r.shop[i]=1;return "Local shop taken for scrap.";
 case StoryAction::OperateShop:
  if(!r.shop[i]||r.shopAuto[i]||r.shopDay[i]==d||!ready()||t.stock<2||r.shopBalance[i]>999990)return "Shop operation unavailable today.";
  r.shopDay[i]=d;t.stock-=2;r.shopBalance[i]+=t.power?6:4;effort();return "Shop operated; revenue stored for collection.";
 case StoryAction::AutomateShop:
  if(!r.shop[i])return "Buy a shop first.";
  r.shopAuto[i]=!r.shopAuto[i];return r.shopAuto[i]?"Automatic shop operation enabled tomorrow.":"Automatic shop operation paused.";
 case StoryAction::CollectShop:
  if(!r.shop[i]||!r.shopBalance[i])return "No local shop revenue.";
  if(!p.giveGood(276,std::max(1,std::min(r.shopBalance[i],12))))return "Collection failed; balance retained.";
  r.shopBalance[i]=0;return "Shop goods collected.";
 }
 return "Invalid action.";
}
}
