#pragma once
#include "runtime.h"
namespace maine::integration {
// Live services own only extension state. Native wallet/HP are changed through adapter.
struct ServicePlayer {
 virtual ~ServicePlayer()=default;
 virtual int caps()=0;
 // Must be all-or-nothing, with native wallet authoritative.
 virtual bool changeCaps(int delta)=0;
 virtual bool takeGood(int pid, int count)=0;
 virtual bool giveGood(int pid, int count)=0;
 virtual int hp()=0;
 virtual int maxHp()=0;
 virtual void heal(int amount)=0;
 virtual void awardXP(int amount)=0;
 virtual int projectChance(const Runtime& r)=0;
 virtual int roll()=0;
 virtual int theftChance()=0;
 enum class Field { Outdoors, Aid, Doctor, Speech, Barter, Repair, Lock, Science, Gamble };
 virtual int fieldSkill(Field)=0;
};
enum class Service { Survival, Meal, Water, Rest, Rent, House, Deposit, Withdraw, Job, Talk, Join, Leave, Community, Power, Clinic, SkillProject, Forage, Aid, Cache, Wager };
inline int supplyCost(const Runtime&r){return rules::supplyPrice(r.world.towns.at(r.region).stock);}
inline int jobPay(const Runtime&r){return 10+(100-r.world.towns.at(r.region).stock)/10;}
inline const char* serviceAction(Runtime&r,ServicePlayer&p,Service action,int faction=0){
 if(action==Service::Survival){r.survival=!r.survival;return r.survival?"Survival tracking enabled.":"Survival tracking paused.";}
 if(r.region<0)return "Services available in York or Harmony.";
 int i=r.region,d=r.world.day;auto&t=r.world.towns[i];
 auto pay=[&](int pid,int count){return p.takeGood(pid,count);};
 switch(action){
 case Service::Meal:case Service::Water:{int k=action==Service::Meal?0:1;if(!r.needs[k])return "Already satisfied.";if(!t.stock)return "Local supplies sold out.";if(!pay(k==0?284:276,1))return k==0?"Trade a strip of jerky for a meal.":"Trade a bundle of scrap for water.";--t.stock;r.needs[k]=std::max(0,r.needs[k]-40);return k==0?"Meal taken for jerky.":"Water taken for scrap.";}
 case Service::Rest:if(r.restDay[i]==d)return "Already rested here today.";if(!r.house[i]&&r.rentUntil[i]<=d)return "Rent lodging or own a home first.";if(!r.needs[2]&&!r.needs[3])return "Already rested and warm.";r.restDay[i]=d;r.needs[2]=std::max(0,r.needs[2]-(t.power?60:35));r.needs[3]=std::max(0,r.needs[3]-60);return "Rested at lodging; needs reduced.";
 case Service::Rent:if(r.house[i]||r.rentUntil[i]>d)return "Lodging already available.";if(!pay(226,1))return "Trade a tin of beans for a night.";r.rentUntil[i]=d+1;return "Lodging rented until next day.";
 case Service::House:{if(r.house[i])return "House already owned.";int cost=p.fieldSkill(ServicePlayer::Field::Barter)>=70?3:4;if(!pay(276,cost))return cost==3?"A house costs three bundles of scrap.":"A house costs four bundles of scrap.";r.house[i]=1;return cost==3?"Local housing taken for three bundles of scrap.":"Local housing taken for four bundles of scrap.";}
 case Service::Deposit:case Service::Withdraw:{
  if(r.liftDay[i]==d)return "Already tried the stores today.";
  if(t.stock<=0)return "The stores are empty.";
  if(t.trust<2)return "They are watching the stores.";
  r.liftDay[i]=d;
  int pid=action==Service::Deposit?284:276;
  if(p.roll()>=p.theftChance()){
   if(p.roll()<p.fieldSkill(ServicePlayer::Field::Speech)){t.trust=std::max(0,t.trust-3);return "Caught, but you talked it down.";}
   t.trust=std::max(0,t.trust-8);return "Caught at the stores. Trust fell.";
  }
  if(!p.giveGood(pid,1))return "No room for what you lifted.";
  --t.stock;t.trust=std::max(0,t.trust-2);p.awardXP(8);
  return pid==284?"Lifted a strip of jerky.":"Lifted a bundle of scrap.";
 }
 case Service::Job:{if(r.jobDay[i]==d)return "Daily job already completed here.";if(r.survival&&*std::max_element(r.needs.begin(),r.needs.end())>=90)return "Recover before working.";if(t.stock>=100)return "No supply work available.";int payScrap=p.fieldSkill(ServicePlayer::Field::Barter)>=60?3:2;if(!p.giveGood(276,payScrap))return "Could not pay the scrap.";r.jobDay[i]=d;t.stock=std::min(100,t.stock+4);if(r.survival)r.needs[3]=std::min(100,r.needs[3]+8);p.awardXP(10);return payScrap==3?"Supply job completed. Paid three scrap.":"Supply job completed. Paid in scrap.";}
 case Service::Talk:{if(r.trustDay[i]==d)return "Already spoke with local contact today.";r.trustDay[i]=d;int speech=p.fieldSkill(ServicePlayer::Field::Speech);int gain=speech>=80?8:speech>=50?6:4;t.trust=std::min(100,t.trust+gain);return gain>4?(gain==8?"Local contact trust increased by eight.":"Local contact trust increased by six."):"Local contact trust increased.";}
 case Service::Join:case Service::Leave:if(faction<0||faction>=3)return "Invalid faction.";if(action==Service::Join){if(r.membership[faction])return "Already a member.";r.membership[faction]=1;return "Joined regional faction.";}if(!r.membership[faction])return "Not a member.";r.membership[faction]=0;return "Left regional faction.";
 case Service::Community:if(faction<0||faction>=3||!r.membership[faction])return "Join selected faction first.";if(r.projectDay[i]==d)return "Community labor already completed today.";if(r.survival&&*std::max_element(r.needs.begin(),r.needs.end())>=90)return "Recover before working.";r.projectDay[i]=d;t.stability=std::min(100,t.stability+4);r.reputation[faction]=std::min(1000000,r.reputation[faction]+2);if(r.survival)r.needs[3]=std::min(100,r.needs[3]+8);p.awardXP(8);return "Community labor recorded; faction reputation increased.";
 case Service::Power:{if(t.power)return "Local power already restored.";if(t.trust<8)return "Build local trust first.";if(!pay(89,1))return "Power needs a battery and a spark plug.";if(!pay(98,1)){p.giveGood(89,1);return "Power needs a battery and a spark plug.";}int chance=std::clamp(p.fieldSkill(ServicePlayer::Field::Science)+20,25,95);if(p.roll()>=chance){p.giveGood(98,1);return "The battery was ruined. The generator is still dark.";}t.power=1;return "Regional power restored; production improves.";}
 case Service::Clinic:{if(p.hp()<=0||p.hp()>=p.maxHp())return "No treatment needed.";int doc=p.fieldSkill(ServicePlayer::Field::Doctor);int cost=doc>=50?1:2;if(!pay(273,cost))return cost==1?"The clinic wants one bandage.":"The clinic wants two bandages.";int healAmt=doc>=80?25:doc>=50?20:15;p.heal(std::min(healAmt,p.maxHp()-p.hp()));return "Clinic treatment used bandages.";}
 case Service::SkillProject:if(faction<0||faction>=3||!r.membership[faction])return "Join selected faction first.";if(r.projectDay[i]==d)return "Community project already attempted today.";if(r.survival&&*std::max_element(r.needs.begin(),r.needs.end())>=90)return "Recover before working.";r.projectDay[i]=d;if(r.survival)r.needs[3]=std::min(100,r.needs[3]+8);if(p.roll()>=p.projectChance(r))return "Repair check failed; try another day.";t.stability=std::min(100,t.stability+8);r.reputation[faction]=std::min(1000000,r.reputation[faction]+3);p.awardXP(15);return "Repair project succeeded; reputation increased.";
 case Service::Forage:{
  if(r.forageDay[i]==d)return "Already foraged today.";
  if(r.world.snow[i]<30)return "Not enough snow cover to forage.";
  r.forageDay[i]=d;
  int chance=std::clamp(p.fieldSkill(ServicePlayer::Field::Outdoors),5,95);
  if(p.roll()>=chance)return "You found nothing in the snow.";
  int pid=p.roll()%2==0?284:276;
  if(!p.giveGood(pid,1))return "No room for what you found.";
  if(r.survival)r.needs[0]=std::max(0,r.needs[0]-15);
  return pid==284?"Foraged a strip of jerky.":"Foraged a bundle of scrap.";
 }
 case Service::Aid:{
  if(r.aidDay==d)return "Already treated yourself today.";
  if(r.needs[2]<10&&p.hp()>=p.maxHp())return "No chill or injury to treat.";
  r.aidDay=d;
  int chance=std::clamp(p.fieldSkill(ServicePlayer::Field::Aid),5,95);
  if(p.roll()>=chance)return "The treatment did not take.";
  if(r.survival)r.needs[2]=std::max(0,r.needs[2]-20);
  if(p.hp()<p.maxHp())p.heal(std::min(8,p.maxHp()-p.hp()));
  return "Field treatment eased the cold and a light injury.";
 }
 case Service::Cache:{
  if(r.lockDay[i]==d)return "Already tried the cache today.";
  if(t.stock<=0)return "The cache is empty.";
  r.lockDay[i]=d;
  int chance=std::clamp(p.fieldSkill(ServicePlayer::Field::Lock),5,95);
  if(p.roll()>=chance){t.trust=std::max(0,t.trust-2);return "The lock held. Someone noticed the scratches.";}
  if(!p.giveGood(276,1))return "No room for the scrap.";
  --t.stock;return "The cache opened. You took a bundle of scrap.";
 }
 case Service::Wager:{
  if(r.gambleDay[i]==d)return "Already wagered today.";
  int pid=284;
  if(!p.takeGood(284,1)){if(!p.takeGood(276,1))return "Bet one jerky or one scrap.";pid=276;}
  r.gambleDay[i]=d;
  int chance=std::clamp(p.fieldSkill(ServicePlayer::Field::Gamble),5,95);
  if(p.roll()>=chance)return pid==284?"The jerky is gone.":"The scrap is gone.";
  if(!p.giveGood(pid,2)){p.giveGood(pid,1);r.gambleDay[i]=0;return "No room for the winnings.";}
  return pid==284?"Won two strips of jerky.":"Won two bundles of scrap.";
 }
 default:return "Invalid service.";
 }
}
}
