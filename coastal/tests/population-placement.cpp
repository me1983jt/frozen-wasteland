#include "../engine/src/maine/population-placement.h"
#include <cassert>
#include <set>
int main(){using namespace maine::population; std::set<int> ids; int total=0; for(int m=0;m<348;++m){int t=target(m); total+=plan(m,0,false,[&](int pid){assert(ids.insert(pid).second);return true;}); for(int n=0;n<=t+2;++n){assert(plan(m,n,false,[](int){return true;})==deficit(m,n));assert(plan(m,n,true,[](int){assert(false);return true;})==0);} assert(plan(m,0,false,[](int){return false;})==0);}assert(total==265&&ids.size()==265);assert(plan(181,-1,false,[](int){assert(false);return true;})==0);}
