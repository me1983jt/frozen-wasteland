#include "maine/floor-library.h"
#include <cassert>
#include <cstdio>
int main(){using namespace maine::floor_library;
for(int id:{2289,2290}){assert(family("grass.frm",id,true,false)==8);assert(family("grass.frm",id,false,false)==0);assert(terrainBlend(8,id,true,false,20,30,42,28,3020).second==-1);}
assert(family("woodfloor.frm",100,true,false)==7);
assert(family("metalflr.frm",100,true,false)==9);
assert(family("concrete.frm",100,true,false)==9);
assert(family("concrete.frm",100,false,false)==5);
assert(family("brick.frm",100,false,false)==5);
assert(family("linoleum.frm",100,true,false)==8);
assert(family("sand.frm",100,false,true)==6);
assert(family("sand.frm",100,false,false)==2);
assert(family("water.frm",100,true,true)==-1);
assert(family("road.frm",18,true,false)==4);
puts("Floor classification regression tests passed");}
