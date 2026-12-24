#include "maine/floor-library.h"
#include <cassert>
int main(){using namespace maine::floor_library;
for(int f=-1;f<11;++f)if(f!=0){for(int id:{2289,2290,100}){assert(terrainFamily(f,id,false,false,10,20,42)==f);auto b=terrainBlend(f,id,false,false,10,20,42,0,2010);assert(b.first==variant(f,2010,id)&&((f==4||f==5)?b.second>=0:b.second==-1));}}
assert(family("grasstile.frm",100,false,false)==0);
assert(family("foresttile.frm",100,false,false)==3);
assert(family("snowtile.frm",100,false,false)==1);
assert(family("dirtfloor.frm",100,false,false)==2);
assert(family("sand.frm",100,true,true)==8);
}
