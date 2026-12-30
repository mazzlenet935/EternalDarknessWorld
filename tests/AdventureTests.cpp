#include "Adventure.h"
#include <sstream>
#include <iostream>
using namespace edw;
using namespace edw::adventure;
using namespace edw::voxel;
int main(){
 World w(true);auto& t=*w.terrain;
 auto h=t.ray(.5f,7.4f,.5f,0,-1,0);
 if(!h.hit||h.cell!=I{0,4,0}||h.previous!=I{0,5,0}||h.previousMicro.y!=80)return 1;
 auto p=t.planPlace(h,Stone,false,16);if(!p.valid||overlaps(p,{.5f,5,.5f})==false||overlaps(p,{2.5f,5,.5f}))return 2;
 if(!t.place(h,Stone,false,16)||t.get({0,5,0})!=Stone)return 3;
 h=t.ray(-1.5f,5.5f,.5f,1,0,0);if(!h.hit||h.previous!=I{-1,5,0})return 4;
 auto micro=t.planPlace(h,Stone,true,4);if(!micro.valid||micro.cell!=I{-1,5,0}||micro.start.x!=12)return 5;
 if(!t.place(h,Stone,true,4)||t.integrity({-1,5,0})!=64.f/4096)return 6;
 Bag b;b.assign(1,Sword);b.select(-1);if(b.selected!=8||b.item()!=Campfire)return 7;
 std::stringstream ss;b.save(ss);Bag c;if(!c.load(ss)||c.selected!=8||c.hot[1]!=Sword)return 8;
 b.tab=Weapons;if(b.items(t)!=std::vector<int>{Sword})return 9;
 b.tab=Skills;if(b.items(t)!=std::vector<int>{Magic}||classify(Magic).transferable())return 101;
 std::vector<Drop> denied;if(dropSelected(t,denied,Magic,{},0)||!denied.empty())return 102;
 for(int i=0;i<items::CatalogCount;++i)if(category(items::Base+i)==All)return 103;
 if(category(items::Base+10)!=Drinks||category(items::Base+11)!=Objects||category(Stone)!=Materials)return 104;
 t.creative=false;b.tab=Materials;for(int id:b.items(t))if(t.stock[id]<=0)return 10;
 populate(t);if(t.mobs.size()!=12)return 11;
 int hostile=0;for(auto& m:t.mobs)hostile+=m.kind==3;if(hostile!=6)return 12;
 t.mobs.resize(1); auto& m=t.mobs[0];m={4,5,4,0,20,3};float hp=t.health;
 for(int i=0;i<50;++i)updateMobs(t,{4,5,6},.1f);
 if(t.health>=hp||std::hypot(m.x-4,m.z-6)>2)return 13;
 t.creative=true;hp=t.health;for(int i=0;i<20;++i)updateMobs(t,{4,5,6},.1f);if(t.health!=hp)return 14;
 m.hp=0;for(int i=0;i<210;++i)updateMobs(t,{4,5,6},.1f);if(m.hp<=0)return 15;
 std::vector<Drop> drops;t.creative=false;t.stock[Stone]=voxel::Units;
 if(!dropSelected(t,drops,Stone,{.5f,5,2.5f},0)||t.stock[Stone]!=0||drops.size()!=1)return 16;
 for(int i=0;i<30;++i)updateDrops(t,drops,{.5f,5,3.7f},.05f);
 if(!drops.empty()||t.stock[Stone]!=voxel::Units)return 17;
 std::cout<<"Exact face targeting, placement preview, micro placement, bag, NPC chase, survival damage and respawn passed\n";
}
