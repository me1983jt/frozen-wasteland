#include "maine/world-art.h"
#include <cassert>
#include <climits>
using namespace maine::world_art;
int main(){
 Image a;
 assert(loadRGBA(2,1,{200,100,50,255,255,0,0,0},a));
 assert(!loadRGBA(2,1,{1},a)&&a.valid());
 assert(!loadRGBA(-1,1,{},a));
 std::vector<uint8_t> d(12,20);
 assert(composite(d.data(),d.size(),2,1,12,a,0,0,128));
 assert(d[0]==100&&d[1]==50&&d[2]==25&&d[3]==255);
 for(int i=4;i<12;++i)assert(d[i]==20);
 assert(!composite(d.data(),7,2,1,8,a,0,0));
 assert(!composite(d.data(),d.size(),2,1,0,a,0,0));
 assert(composite(d.data(),d.size(),2,1,12,a,INT_MAX,INT_MIN));
 assert(loadRGBA(2,1,{0,0,0,0,220,120,20,128},a));
 d.assign(12,20);
 assert(composite(d.data(),d.size(),2,1,12,a,-1,0));
 assert(d[0]==120&&d[1]==70&&d[2]==20&&d[3]==255);
 for(int i=4;i<12;++i)assert(d[i]==20);
 Surface surface;
 assert(surface.resize(2,1));
 std::vector<uint8_t> palette(768,0);
 palette[3]=40;palette[4]=80;palette[5]=120;
 const uint8_t indexed[]={1,0,99};
 assert(surface.importIndexed(indexed,sizeof(indexed),3,palette.data(),palette.size()));
 assert(surface.pixels[0]==40&&surface.pixels[1]==80&&surface.pixels[2]==120&&surface.pixels[3]==255);
 assert(!surface.importIndexed(indexed,1,3,palette.data(),palette.size()));
 assert(!surface.resize(0,1)&&surface.width==2);
 assert(loadRGBA(1,1,{200,100,0,128},a));
 assert(surface.draw(a,0,0));
 assert(surface.pixels[0]==120&&surface.pixels[1]==90&&surface.pixels[2]==60);
 Image decoded;
 assert(Surface::decodeIndexed(2,1,indexed,sizeof(indexed),3,palette.data(),palette.size(),decoded));
 assert(decoded.rgba[0]==40&&decoded.rgba[3]==255&&decoded.rgba[7]==0);
 assert(!Surface::decodeIndexed(2,1,indexed,1,3,palette.data(),palette.size(),decoded));
 assert(decoded.valid());
 assert(Surface::decodeIndexed(2,1,indexed,sizeof(indexed),3,palette.data(),palette.size(),decoded,-1));
 assert(decoded.rgba[7]==255);
}
