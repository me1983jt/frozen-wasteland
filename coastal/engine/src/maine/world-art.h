#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <utility>
#include <algorithm>
namespace maine::world_art {
struct Image {
 int width=0,height=0;
 std::vector<uint8_t> rgba;
 bool valid() const { return width>0 && height>0 && width<=4096 && height<=4096 && rgba.size()==size_t(width)*height*4; }
};
inline bool loadRGBA(int w,int h,const std::vector<uint8_t>& bytes,Image& out) {
 if(w<1||h<1||w>4096||h>4096||bytes.size()!=size_t(w)*h*4)return false;
 Image next{w,h,bytes};out=std::move(next);return true;
}
inline uint8_t blend(uint8_t s,uint8_t d,uint8_t a) {
 return uint8_t((unsigned(s)*a+unsigned(d)*(255-a)+127)/255);
}
// Destination is an opaque RGBA8 surface. Pitch and capacity are in bytes.
inline bool composite(uint8_t* dst,size_t capacity,int w,int h,size_t pitch,const Image& src,int x,int y,unsigned light=256) {
 if(!dst||!src.valid()||w<1||h<1||pitch/4<size_t(w)||size_t(h)>capacity/pitch)return false;
 light=std::min(light,256u);
 for(int sy=0;sy<src.height;++sy){
  int64_t dy=int64_t(y)+sy;if(dy<0||dy>=h)continue;
  for(int sx=0;sx<src.width;++sx){
   int64_t dx=int64_t(x)+sx;if(dx<0||dx>=w)continue;
   const auto* s=&src.rgba[(size_t(sy)*src.width+sx)*4];
   if(!s[3])continue;
   auto* d=dst+size_t(dy)*pitch+size_t(dx)*4;
   for(int c=0;c<3;++c)d[c]=blend(uint8_t(unsigned(s[c])*light/256),d[c],s[3]);
   d[3]=255;
  }
 }
 return true;
}
// Owned RGBA framebuffer; indexed input is retained only as a migration bridge.
struct Surface {
 int width=0,height=0;
 std::vector<uint8_t> pixels;
 bool resize(int w,int h) {
  if(w<1||h<1||w>4096||h>4096)return false;
  std::vector<uint8_t> next(size_t(w)*h*4,0);
  for(size_t i=3;i<next.size();i+=4)next[i]=255;
  pixels.swap(next);width=w;height=h;return true;
 }
 bool importIndexed(const uint8_t* src,size_t capacity,size_t pitch,const uint8_t* rgb,size_t paletteSize) {
  if(!src||!rgb||paletteSize<768||width<1||height<1||pitch<size_t(width)||size_t(height)>capacity/pitch||pixels.size()!=size_t(width)*height*4)return false;
  for(int y=0;y<height;++y)for(int x=0;x<width;++x){
   auto index=src[size_t(y)*pitch+x];auto* d=&pixels[(size_t(y)*width+x)*4];
   for(int c=0;c<3;++c)d[c]=rgb[size_t(index)*3+c];
   d[3]=255;
  }
  return true;
 }
 // Convert legacy transparent sprites once at the asset boundary.
 static bool decodeIndexed(int w,int h,const uint8_t* src,size_t capacity,size_t pitch,const uint8_t* rgb,size_t paletteSize,Image& out,int transparent=0) {
  if(!src||!rgb||paletteSize<768||w<1||h<1||w>4096||h>4096||pitch<size_t(w)||size_t(h)>capacity/pitch)return false;
  Image next{w,h,std::vector<uint8_t>(size_t(w)*h*4)};
  for(int y=0;y<h;++y)for(int x=0;x<w;++x){
   const auto index=src[size_t(y)*pitch+x];
   auto* d=&next.rgba[(size_t(y)*w+x)*4];
   for(int c=0;c<3;++c)d[c]=rgb[size_t(index)*3+c];
   d[3]=index==transparent?0:255;
  }
  out=std::move(next);return true;
 }
 bool draw(const Image& image,int x,int y,unsigned light=256){
  return composite(pixels.data(),pixels.size(),width,height,size_t(width)*4,image,x,y,light);
 }
};
}
