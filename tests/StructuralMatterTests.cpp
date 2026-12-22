#include "VoxelWorld.h"
#include "HandActions.h"
#include <iostream>
#include <cstdlib>
using namespace edw::voxel;
static void check(bool b,const char* msg){if(!b){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){
 Terrain t;t.generate();t.creative=true;I p{0,5,0};t.set(p,Stone);Hit h{p,{0,5,-1},{8,8,8},{},Stone,true};
 auto old=t.stock[Stone];check(t.mine(h,5,ImpactShape::Slash,0,0,1,true),"slash");
 auto m=t.matter.at(p);check(!m[idx(15,8,8)]&&m[idx(8,12,8)],"directional flat slash");check(t.stock[Stone]-old==recovered(4096-int(m.count())),"exact yield");
 t.set(p,Stone);check(t.mine(h,4,ImpactShape::Pierce,0,0,1,true),"piercing");m=t.matter.at(p);check(!m[idx(8,8,14)]&&m[idx(12,8,8)],"deep narrow piercing");
 t.set(p,Stone);std::bitset<Units> two;two.set(idx(8,8,0));two.set(idx(8,8,2));two.set(idx(8,8,3));t.matter[p]=two;
 auto a=t.ruptureAssist(p,.53f,5.53f,-1.f,0,0,4);check(a&&a->micro==I{8,8,0},"near visible solitary voxel");
 check(!t.ruptureAssist(p,.53f,5.53f,-1.f,3.14f,0,4),"never turn backwards");
 t.set({0,5,-1},Stone);check(!t.ruptureAssist(p,.53f,5.53f,-2.f,0,0,4),"cannot aim through blocker");
 Terrain camp;camp.generate();camp.campActive=true;camp.campCenter={0,5,0};I weak{0,5,0};camp.set(weak,Stone);std::bitset<Units> bits;for(int y=0;y<16;++y)bits.set(idx(0,y,0));bits.set(idx(8,8,8));camp.matter[weak]=bits;camp.tick(.1f);check(camp.matter.at(weak).count()==16&&!camp.fragments.empty(),"detached piece inside camp");check(camp.repairs.empty(),"no camp regeneration");
 camp.set({3,10,3},Stone);for(int i=0;i<40;++i)camp.tick(.1f);check(camp.get({3,10,3})==Air,"critical camp collapse");
 edw::adventure::HandGesture g;g.down(edw::adventure::Pick);g.up();check(g.tick(.01f)==edw::adventure::HandEvent::Mine,"quick tool strike");g.down(Grass);g.up();check(g.tick(.01f)==edw::adventure::HandEvent::Mine,"blocks mine quickly");
 std::cout<<"Directional matter, exact yield, visible rupture assistance, camp physics and quick tools passed\n";
}
