#include "maine/floor-library.h"
#include <cassert>
#include <algorithm>
int main(){using namespace maine::floor_library; unsigned char native[2880],out[2880],pal[768]={},mapped[256]={},table[32768]; mapped[1]=1;std::fill_n(table,32768,1);for(int i=0;i<2880;i++)native[i]=i%3?2:0;for(int k=0;k<600;k++){assert(render(k,native,out,80,36,pal,mapped,table));for(int i=0;i<2880;i++)assert(out[i]==(native[i]?1:0));} assert(family("grass01.frm",2289,false,false)==0);assert(family("sand.frm",100,false,true)==6);assert(family("sand.frm",100,false,false)==2);assert(family("water.frm",100,false,false)==-1);for(int f=0;f<11;f++)for(unsigned i=0;i<10000;i++){int v=variant(f,i,18);assert(v>=ranges[f][0]&&v<ranges[f][0]+ranges[f][1]);assert(v==variant(f,i,18));}native[0]=229;assert(!render(0,native,out,80,36,pal,mapped,table));assert(!render(0,native,out,79,36,pal,mapped,table));native[0]=2;std::fill_n(table,32768,0);assert(render(0,native,out,80,36,pal,mapped,table));assert(out[0]==1);
    // York colors still use native cutouts and the indexed fallback lookup.
    std::array<uint16_t, 2880> yorkColors{};
    yorkColors.fill(yorkSurface(4, 0, 8192, 8192, 181));
    mapped[2] = 1;
    table[yorkColors[0]] = 2;
    native[1] = 0;
    assert(render(0, native, out, 80, 36, pal, mapped, table, -1, 0, yorkColors.data()));
    assert(out[0] == 2 && out[1] == 0);
    assert(yorkSurface(4, 0, 8192, 8192, 181) != yorkSurface(7, 0, 8192, 8192, 181));
}
