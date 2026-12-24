#include "maine/floor-library.h"
#include <cassert>
#include <cstdio>
int main(){using namespace maine::floor_library;
for(int f:{4,5,7,8,9}) for(int id:{18,100,2289}) for(unsigned s=0;s<10000;s++) assert(variant(f,s,id)==variant(f,0,id));
for(int f:{0,1,2,3,6}) {bool different=false;for(unsigned s=1;s<100;s++) different|=variant(f,s,100)!=variant(f,0,100);assert(different);}
for(auto n:{"crosswalk.frm","stripe.frm","marking.frm"}) assert(family(n,100,false,false)==-1);
puts("Manufactured surface consistency, natural variation and marking protection passed");}
