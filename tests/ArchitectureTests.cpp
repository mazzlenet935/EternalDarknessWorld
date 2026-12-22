#include "Architecture.h"
#include "NpcAppearance.h"
#include <iostream>
#include <sstream>
using namespace edw;
using namespace edw::architecture;
int main(){
 World w(true);auto& t=*w.terrain;t.creative=true;Editor e;Vec player{-20,5,-20};
 auto room=plan(Room,{0,0,0},{64,0,64},0,voxel::Stone);
 if(room.boxes.size()!=5||!e.append(t,room,player))return 1;
 if(!t.solidAt(2,6,.03f)||t.solidAt(2,6,2)||!t.solidAt(2,5.06f,2))return 2;
 auto roof=plan(Roof,{0,0,0},{64,0,64},0,voxel::Stone);
 if(!roofSupported(t,roof)||!e.append(t,roof,player))return 3;
 auto hole=opening(e.pieces[0],{32,96,0},false);if(!hole||!e.cut(t,0,*hole,player))return 4;
 if(t.staticSolidAt(2,6,.03f)||!t.solidAt(2,7.6f,.03f))return 5;
 if(!e.history(t,false,player)||!t.solidAt(2,6,.03f)||!e.history(t,true,player)||t.staticSolidAt(2,6,.03f))return 6;
 if(e.append(t,plan(Wall,{160,0,0},{224,0,0},0,voxel::Stone),{12,5,0}))return 7;
 for(int i=0;i<100;++i)t.tick(.1f);if(!t.solidAt(2,7.6f,.03f)||t.staticSolidAt(2,6,.03f))return 8;
 std::stringstream s;t.save(s);e.save(s);voxel::Terrain r;Editor f;if(!r.load(s)||!f.load(s,r)||f.pieces.size()!=2||!r.architectural.contains({2,7,0})||r.staticSolidAt(2,6,.03f))return 9;
 if(!t.solidAt(2,6,.03f)||t.dynamicBoxes.size()!=1)return 13;
 if(!e.toggleNearest({2,5,-1}))return 14;
 for(int i=0;i<30;++i)e.advance(t,player,.05f);
 if(e.pieces[0].portals[0].progress<.99f||t.solidAt(2,6,.03f))return 15;
 auto stairs=plan(Stairs,{160,0,16},{240,0,32},0,voxel::Stone);if(stairs.boxes.size()!=16||!e.append(t,stairs,player))return 10;
 if(t.floorBelow(10.1f,8,1.5f)<5.1f||t.floorBelow(14.9f,9,1.5f)<7.9f)return 11;
 for(size_t i=0;i<12;++i){auto a=npc::generate(123,i),b=npc::generate(123,i);if(!appearance::valid(a.look)||a.name!=b.name||a.look.body!=b.look.body||lowpoly::femaleBody(a.look.body)!=(i%2==0)||a.look.hair<1)return 12;}
 std::cout<<"Room, roof support, opening, undo/redo, player protection, voxel persistence, stairs and NPC variety passed\n";
}
