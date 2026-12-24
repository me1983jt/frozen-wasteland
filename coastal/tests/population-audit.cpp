#include "../engine/src/maine/population-audit.h"
#include <cassert>
int main(){int total=0,n=0;for(int i=0;i<348;++i){int t=maine::population::target(i);total+=t;n+=t>0;assert(maine::population::deficit(i,t)==0);assert(maine::population::deficit(i,0)==t);}assert(total==265&&n==18);assert(maine::population::target(152)==0);}
