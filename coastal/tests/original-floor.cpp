#include "maine/original-floor.h"
#include <cassert>
#include <cstring>
int main(){unsigned char p[2880],pal[768]={},mapped[256]={}; mapped[1]=1; auto s=maine::original_floor::select("grass01.frm"); for(int i=0;i<2880;i++)p[i]=s[i*4+3]?2:0; assert(maine::original_floor::apply("grass01.frm",p,2880,80,36,pal,mapped)); for(int i=0;i<2880;i++)assert(p[i]==(s[i*4+3]?1:0)); p[0]=s[3]?0:2; assert(!maine::original_floor::apply("grass01.frm",p,2880,80,36,pal,mapped)); assert(!maine::original_floor::select("unknown.frm"));}
