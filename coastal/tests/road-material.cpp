#include "maine/floor-library.h"
#include <cassert>
int main(){using namespace maine::floor_library; assert(roadMaterial("asphalt.frm",100));assert(roadMaterial("road2.frm",101));assert(roadMaterial("",18));assert(!roadMaterial("sidewalk.frm",100));assert(family("roadsidewalk.frm",100,false,false)==5);for(int i=0;i<100;i++){assert(terrainFamily(0,2289,false,true,i,0,42)==2);assert(terrainFamily(8,2289,true,true,i,0,42)==8);}}
