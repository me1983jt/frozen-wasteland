#pragma once
#include <algorithm>
namespace maine::material_ui {
struct Rect {int x,y,w,h;};
struct Colors {unsigned char edge,olive,oliveLight,oliveDark,rust,rustLight,pine,pineLight,pineDark,rivet;};
inline unsigned hash(unsigned x,unsigned y){unsigned n=x*374761393u+y*668265263u;n=(n^(n>>13))*1274126177u;return n^(n>>16);}
inline int weathering(int x, int y, int scale)
{
 const int cellX=x/scale, cellY=y/scale;
 const int weightX=x%scale, weightY=y%scale;
 const auto sample=[](int u,int v){return static_cast<int>(hash(u,v)&255u);};
 const int top=sample(cellX,cellY)*(scale-weightX)+sample(cellX+1,cellY)*weightX;
 const int bottom=sample(cellX,cellY+1)*(scale-weightX)+sample(cellX+1,cellY+1)*weightX;
 return (top*(scale-weightY)+bottom*weightY)/(scale*scale);
}

// Pixel artwork for a countersunk rivet. The same corner stamp works on
// narrow buttons and full-width panels without stretching its highlights.
inline unsigned char rivetPixel(int x, int y, Colors c, unsigned char surface)
{
 static constexpr int stamp[5][5] = {
  {0, 1, 1, 1, 0},
  {1, 3, 3, 2, 1},
  {1, 3, 2, 2, 1},
  {1, 2, 2, 1, 1},
  {0, 1, 1, 1, 0},
 };
 const unsigned char shades[] = {surface, c.edge, c.oliveDark, c.rivet};
 return shades[stamp[y+2][x+2]];
}

inline void texture(unsigned char* b,int pitch,int w,int h,Rect r,Colors c,bool wood,bool pressed=false,bool selected=false,bool enabled=true){
 if(!b||w<=0||h<=0||pitch<w||r.w<2||r.h<2)return;
 for(int y=std::max(0,r.y);y<std::min(h,r.y+r.h);++y)for(int x=std::max(0,r.x);x<std::min(w,r.x+r.w);++x){
  int u=x-r.x,v=y-r.y;unsigned n=hash(u,v);unsigned char p;
  if(u==0||v==0||u==r.w-1||v==r.h-1)p=c.edge;
  else if (wood) {
   const int seam=v%13;
   const int grain=weathering(u/4,v+(v/13)*11,4);
   p=c.pine;
   if (seam==0 || grain<82) p=c.pineDark;
   else if ((seam==1 && grain>118) || grain>181) p=c.pineLight;
  }
  else {
   const int right=r.w-1-u, bottom=r.h-1-v;
   const int dx=std::min(u,right), dy=std::min(v,bottom);
   const int radius=std::min({10,r.w/4,r.h/4});
   int edge=std::min(dx,dy);
   if (dx<radius && dy<radius) {
    const int cornerX=radius-dx, cornerY=radius-dy;
    const int distance=cornerX*cornerX+cornerY*cornerY;
    edge=0;
    while (edge<radius && distance<=(radius-edge)*(radius-edge)) ++edge;
   }
   const bool raised=enabled&&!pressed;
   p=raised?c.olive:c.oliveDark;
   if (edge==0) p=c.edge;
   else if (edge==1) p=(raised && (v<bottom || u<right))?c.rustLight:c.oliveDark;
   else if (edge==2) p=(raised && (v<bottom || u<right))?c.oliveLight:c.oliveDark;
   else if (raised) {
    // Fine wear keeps large text surfaces quiet.
    if (n % 53 == 0) p = c.oliveDark;
    else if (n % 67 == 0) p = c.oliveLight;
    if (edge < 9 && n % 13 == 0) p = c.rust;
   }
   if (raised && edge>=1 && edge<=3 && hash(u/5,v/3)%17==0) p=edge==1?c.rustLight:c.rust;
   if (selected && raised && edge==2) p=c.rivet;
  }
  if (!wood && enabled && r.w>=28 && r.h>=22) {
   const int rivetX=u-(u<r.w/2?7:r.w-8);
   const int rivetY=v-(v<r.h/2?7:r.h-8);
   if (rivetX>=-2 && rivetX<=2 && rivetY>=-2 && rivetY<=2) {
    p=rivetPixel(rivetX,rivetY,c,p);
   }
  }
  b[y*pitch+x]=p;
 }
}
inline void frame(unsigned char* b,int pitch,int w,int h,Rect r,Colors c,unsigned char paper,unsigned char grain,int border){
 texture(b,pitch,w,h,r,c,true);if(!b||w<=0||h<=0||pitch<w||border<1||r.w<=2*border||r.h<=2*border)return;
 for(int y=std::max(0,r.y+border);y<std::min(h,r.y+r.h-border);++y)for(int x=std::max(0,r.x+border);x<std::min(w,r.x+r.w-border);++x)b[y*pitch+x]=hash(x-r.x,y-r.y)%113==0?grain:paper;
}
}
