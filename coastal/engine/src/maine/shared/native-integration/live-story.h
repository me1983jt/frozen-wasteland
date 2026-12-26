#pragma once
#include "live-services.h"
#include "live-careers.h"
#include "story-script.h"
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
 case 0:return maine::story::beat("coast", 0)->journal;
 case 1:
  snprintf(line, sizeof(line), "%s Coast %d, inland %d, north %d.", maine::story::beat("coast", 1)->journal, tally[0], tally[1], tally[2]);
  return line;
 case 2:
  snprintf(line, sizeof(line), "%s Coast %d, inland %d, north %d.", maine::story::beat("coast", 2)->journal, tally[0], tally[1], tally[2]);
  return line;
 case 3:
  snprintf(line, sizeof(line), "%s Coast %d, inland %d, north %d.", maine::story::beat("coast", 3)->journal, tally[0], tally[1], tally[2]);
  return line;
 case 4:
  snprintf(line, sizeof(line), "%s Coast %d, inland %d, north %d.", maine::story::beat("coast", 4)->journal, tally[0], tally[1], tally[2]);
  return line;
 default:
  switch(r.coastQuest){
  case 1:
   switch(r.world.towns[4].authority){
   case 1:return "The inland holds the state. Three towns agreed, which almost never happens.";
   case 2:return "The north holds the state. Three towns agreed. Don't waste it.";
   default:return "The coast holds the state. Three towns agreed, and the shouting stopped.";
   }
  case 3:
   switch(r.world.towns[4].authority){
   case 1:return "You forced it. The inland holds a state that wanted to stay split.";
   case 2:return "You forced it. The north holds a state that did not vote for them.";
   default:return "You forced it. The coast holds the mess, and the towns are still angry.";
   }
  default:
   switch(r.world.towns[4].authority){
   case 1:return "No union. The inland takes the scraps because the coast couldn't agree.";
   case 2:return "No union. The north takes it. The rest can freeze.";
   default:return "No union. The coast keeps the pieces. The state stays broken.";
   }
  }
 }
}
enum class StoryAction { Intro, YorkSkill, YorkLabor, CouncilSkill, CouncilLabor, Post, BuyShop, OperateShop, AutomateShop, CollectShop };
inline const char* storyAction(Runtime& r,ServicePlayer& p,CareerPlayer& career,StoryAction action,int faction){
 if(r.region!=0&&r.region!=4)return "Available in York or Harmony.";
 if(faction<0||faction>2)return "Invalid faction.";
 int i=r.region,d=r.world.day;auto& t=r.world.towns[i];
 auto ready=[&](){return !r.survival||*std::max_element(r.needs.begin(),r.needs.end())<90;};
 auto effort=[&](){if(r.survival)r.needs[3]=std::min(100,r.needs[3]+8);};
 switch(action){
 case StoryAction::Intro:
  return "Start with Jordan in York. The cart's late. Nobody votes until you find it.";
 case StoryAction::YorkSkill:case StoryAction::YorkLabor:
  return "The towns vote on the road. Talk to whoever the journal names, not a committee.";
 case StoryAction::CouncilSkill:case StoryAction::CouncilLabor:
  return "Harmony doesn't hold the state. Justin chooses on the farm, after the chores.";
 case StoryAction::Post:
  if(r.coastStep<5)return "Portland has not counted yet.";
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
