#include "maine/town-life.h"
#include <cassert>
static_assert(maine::town_life::wanderRadius >= maine::town_life::residentSpawnRadius);
int main(){int mobile=0;for(auto r:maine::town_life::residents){using maine::town_life::canWander;assert(!canWander(r.pid,559));assert(!canWander(r.pid,2100));assert(canWander(r.pid,600)==!r.merchant);assert(canWander(r.pid,2059)==!r.merchant);mobile+=canWander(r.pid,1200);}assert(mobile>0&&mobile<265);assert(!maine::town_life::canWander(-1,1200));}
