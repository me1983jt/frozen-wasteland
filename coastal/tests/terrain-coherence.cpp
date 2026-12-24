#include "maine/floor-library.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
int main(){using namespace maine::floor_library;int counts[3]={};int same=0,total=0;for(unsigned y=0;y<100;y++)for(unsigned x=0;x<100;x++){int f=terrainFamily(0,2289,false,false,x,y,42);assert(f>=0&&f<=2);counts[f]++;assert(f==terrainFamily(0,2289,false,false,x,y,42));assert(terrainFamily(0,2289,false,true,x,y,42)==2);assert(terrainFamily(8,2289,true,true,x,y,42)==8);assert(terrainFamily(4,18,false,false,x,y,42)==4);if(x){same+=f==terrainFamily(0,2289,false,false,x-1,y,42);total++;assert(std::abs(snowField(x,y,42)-snowField(x-1,y,42))<=37);}}for(int n:counts)assert(n>0);assert(same*100/total>75);printf("10000 cells: mixed=%d snow=%d dirt=%d; adjacent same family=%d%%\n",counts[0],counts[1],counts[2],same*100/total);}
