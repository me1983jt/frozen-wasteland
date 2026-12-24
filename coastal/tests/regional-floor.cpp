#include "maine/floor-library.h"
#include <cassert>
#include <cstdio>
int main(){using namespace maine::floor_library;
for(auto n:{"y2beach.map","y4cape.map","og1.map","oob2.map"}){assert(coastalMap(n));assert(regionalBias(n)==-18);assert(family("sand.frm",100,false,coastalMap(n))==6);}
for(auto n:{"harmst.map","y1vill.map","p2cong.map"})assert(!coastalMap(n));
assert(family("grass.frm",100,true,false)==8);
int blend=0;for(unsigned y=0;y<100;y++)for(unsigned x=0;x<100;x++){auto a=terrainBlend(0,100,false,false,x,y,42,0,y*100+x);blend+=a.second>=0;assert(terrainBlend(8,100,true,false,x,y,42,0,0).second==-1);assert(terrainBlend(2,100,false,true,x,y,42,0,0).second==(snowField(x,y,42)>150?variant(1,0 ,100):variant(4,0,18)));}assert(blend>0);printf("Named grass: %d blended cells; coastal and indoor checks passed\n",blend);}
