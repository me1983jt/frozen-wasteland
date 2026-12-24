#include "maine/atlas-travel.h"
#include "maine/atlas-travel-data.h"
#include "maine/live-world.h"
#include <cassert>
#include <iostream>
int main(){namespace a=maine::atlas_travel;namespace l=maine::live_world;static_assert(sizeof(a::areas)/sizeof(int)==a::townCount);static_assert(sizeof(a::firstMaps)/sizeof(int)==a::townCount);static_assert(sizeof(a::locations)/sizeof(a::locations[0])==a::townCount);static_assert(sizeof(l::centers)/sizeof(l::centers[0])==a::townCount);assert(a::isLinkedMap(22,346)&&a::isLinkedMap(22,347));assert(maine::york_playtest::isNetworkTown(347));l::Point p{l::centers[22][0],l::centers[22][1]};std::cout<<"terrain "<<l::type(p)<<" route "<<l::route({308,968},p).size()<<'\n';assert(l::passable(p));assert(!l::route({308,968},p).empty());}
