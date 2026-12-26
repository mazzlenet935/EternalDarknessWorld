#include "CreatorUI.h"
#include "ECCLayout.h"
#include <sstream>
#include <iostream>
using namespace edw;
int main(){
 creator::Browser b;b.open(creator::Face);b.choose(1,22);if(b.page!=1||creator::faceSlot(b)!=1)return 1;
 b.move(1,23);if(b.page!=1)return 2;b.move(-1,23);if(b.page!=0)return 3;
 b.open(creator::Marks);b.choose(2,179);if(creator::faceSlot(b)!=6||b.page!=14)return 4;
 b.open(creator::Accessories);b.choose(5);if(creator::partSlot(b)!=10)return 5;
 creator::Snapshot s{};creator::History h;h.record(s);s.look.body=1;s.identity.face[0]=2;
 if(!h.undo(s)||s.look.body||s.identity.face[0]||!h.redo(s)||s.look.body!=1||s.identity.face[0]!=2)return 6;
 h.record(s);s.look.body=2;if(!h.future.empty()||!h.undo(s)||s.look.body!=1)return 7;
 if(std::abs(creator::slider(creator::sliderX,0,1))>.001f||std::abs(creator::slider(creator::sliderX+creator::sliderW,0,1)-1)>.001f)return 8;
 dock::Layout desk;
 if(desk.at(589,338)!=dock::Viewport)return 9;
 desk.begin(dock::Parts,10,174,false);desk.move(520,220);
 if(desk.at(521,222)!=dock::Parts)return 10;
 desk.begin(dock::Parts,0,0,true);desk.move(60,20);
 if(desk.get(dock::Parts).w!=250)return 11;
 desk.toggleFull(dock::Inspector);if(!desk.get(dock::Viewport).hidden)return 12;
 desk.show(dock::Viewport);desk.panels[dock::Library].folded=true;
 std::stringstream saved;dock::Layout restored;
 if(!desk.write(saved)||!restored.read(saved)||restored.get(dock::Parts).w!=250||!restored.get(dock::Library).folded)return 13;
 std::cout<<"Creator catalog paging, slot routing, undo/redo and sliders OK\n";
}
