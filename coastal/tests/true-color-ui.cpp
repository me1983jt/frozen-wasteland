#include "maine/painted-button.h"
#include <cassert>
int main(){
 using namespace maine;
 uint8_t native[64]={};
 assert(!true_color_ui::panel(1,8,8,0,0,9,8,native,8,true_color_ui::olive));
 assert(true_color_ui::panel(1,8,8,0,0,8,8,native,8,true_color_ui::olive));
 const auto& cells=hd_ui::layers.at(1).cells;
 assert(cells.size()==64);
 auto p=cells.at(36);
 uint8_t out[16];
 assert(hd_ui::composite(p,0,0,1,1,false,256,out));
 assert(out[3]==255);
 assert(!hd_ui::composite(p,1,0,1,1,false,256,out));
 assert(!hd_ui::composite(p,0,0,1,2,false,256,out));
 assert(!hd_ui::composite(p,0,0,1,1,true,256,out));
 assert(hd_ui::composite(p,0,0,1,1,false,128,out));
 assert(out[0]==p.rgba[0]/2);
 hd_ui::clear(1);
 assert(hd_ui::layers.empty());
 uint8_t mask[64]={}; mask[36]=1;
 assert(true_color_ui::panel(1,8,8,0,0,8,8,native,8,true_color_ui::olive,false,mask));
 assert(hd_ui::layers.at(1).cells.size()==1);
 assert(hd_ui::layers.at(1).cells.count(36)==1);
 hd_ui::clear(1);
 std::vector<uint8_t> art(8*8*16,0);
 art[0]=231; art[1]=119; art[2]=47; art[3]=128;
 assert(true_color_ui::artwork(2,8,8,0,0,8,8,native,8,art));
 assert(hd_ui::layers.at(2).cells.size()==1);
 assert(hd_ui::composite(hd_ui::layers.at(2).cells.at(0),0,0,2,2,false,256,out));
 assert(out[0]==231 && out[1]==119 && out[2]==47 && out[3]==128);
 art.pop_back();
 assert(!true_color_ui::artwork(2,8,8,0,0,8,8,native,8,art));
 hd_ui::clear(2);
 art.push_back(0);
 assert(!true_color_ui::rawArtwork(3,8,8,0,0,8,8,native,8,nullptr,art.size()));
 assert(!true_color_ui::rawArtwork(3,8,8,0,0,8,8,native,8,art.data(),art.size()-1));
 assert(true_color_ui::rawArtwork(3,8,8,0,0,8,8,native,8,art.data(),art.size()));
 assert(hd_ui::layers.at(3).cells.at(0).rgba[3]==128);
 hd_ui::clear(3);
 // Exercise the exact files that Gradle packages and the logical masks
 // used by modal controls, including a resized destination.
 const char* fieldSkills = "engine/os/android/app/src/main/assets/maine/art/ui/field-skills.rgba";
 const char* mainMenu = "engine/os/android/app/src/main/assets/maine/art/ui/main-menu.rgba";
 assert(!true_color_ui::loadArtwork(4,8,8,0,0,8,8,native,8,fieldSkills));
 assert(hd_ui::layers.empty());
 assert(true_color_ui::loadArtwork(4,8,8,0,0,8,8,native,8,fieldSkills,mask,414,282));
 assert(hd_ui::layers.at(4).cells.size()==1);
 assert(hd_ui::layers.at(4).cells.count(36)==1);
 hd_ui::clear(4);
 assert(true_color_ui::loadArtwork(5,8,8,0,0,8,8,native,8,mainMenu,nullptr,640,480));
 assert(hd_ui::layers.at(5).cells.size()==64);
 hd_ui::clear(5);
 hd_ui::ButtonArtwork control;
 control.owner=6;
 control.x=2;
 control.y=3;
 control.width=control.height=2;
 for(int state=0;state<3;++state){
  auto& face=control.states[state];
  face.resize(4);
  face[0].expected=static_cast<uint8_t>(10+state);
  face[0].rgba[0]=static_cast<uint8_t>(100+state);
  face[0].rgba[3]=255;
 }
 hd_ui::buttons.emplace(7,std::move(control));
 for(int state=0;state<3;++state){
  hd_ui::drawButton(7,8,8,state);
  const auto& face=hd_ui::layers.at(6).cells.at(26);
  assert(hd_ui::composite(face,10+state,10+state,6,6,false,256,out));
  assert(out[0]==100+state);
 }
 hd_ui::clear(6);
 hd_ui::drawButton(7,8,8,2);
 assert(hd_ui::layers.at(6).cells.count(26)==1);
 hd_ui::forgetButton(7);
 assert(hd_ui::buttons.empty() && hd_ui::layers.at(6).cells.empty());
 hd_ui::clear(6);
 // A floating HUD, plus companion slots and a modal, exceeds the old limit.
 for (int owner = 10; owner < 23; ++owner)
  assert(true_color_ui::panel(owner,8,8,0,0,8,8,native,8,true_color_ui::olive));
 for (int owner = 10; owner < 23; ++owner) hd_ui::clear(owner);
 std::vector<uint8_t> face(16,255);
 const uint8_t caption[] = {1, 0, 0, 0, 0, 0};
 const uint8_t background[] = {0, 0, 0, 0};
 auto painted = fallout::maineArtworkPixels(2,2,caption,3,face,2,2,0,0,background);
 assert(painted.size()==4 && painted[0].rgba[3]==0 && painted[1].rgba[3]==255);
}
