#include "../engine/src/maine/population-dialogue.h"
#include "../engine/src/maine/population-placement.h"
#include <cassert>
#include <cstring>
int main(){using namespace maine::population; int n=0; for(auto slot:slots){auto text=greeting(slot.pid);assert(text && strlen(text)<256);++n;}assert(n==265);assert(!greeting(-1));assert(!greeting(16777704));assert(!greeting(16777970));}
