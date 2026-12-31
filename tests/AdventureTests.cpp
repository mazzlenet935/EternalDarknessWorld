#include "Telekinesis.h"
#include "ArcShot.h"
#include "BodyState.h"
#include <sstream>
#include <iostream>
using namespace edw;
using namespace edw::adventure;
using namespace edw::voxel;
int main(){
 {
    fluid::ProjectileCharge shot;
    if(shot.update(.9f,true,false,false,false)||shot.total()!=1.f)return 122;
    float single=shot.speed(10.f);
    if(shot.update(.52f,false,true,true,false)||std::abs(shot.total()-1.5f)>.001f)return 123;
    if(shot.update(.5f,false,false,false,false)||shot.total()!=2.f)return 124;
    if(!shot.update(.01f,false,false,false,true)||shot.speed(10.f)<=single)return 125;
    shot.reset();
    if(shot.active()||shot.total()!=0||shot.update(.01f,false,true,false,true))return 126;
    if(!shot.update(.01f,true,true,false,false)||shot.speed(10.f)!=10.f)return 127;
    shot.reset();
    if(shot.update(1.f,true,false,true,false)||!shot.update(.01f,false,true,false,true)||shot.total()!=2.f)return 128;
 }
 {
    World stage(true,true);auto& floor=*stage.terrain;
    {
        Bag quick;quick.hot.fill(Empty);quick.selected=2;
        auto pickup=[&](int id){
            std::vector<Drop> loot{{id,1,{0,6,0},1.1f}};
            updateDrops(floor,loot,{0,6,0},.01f,&quick);
            return loot.empty();
        };
        int food=floor.food;
        if(!pickup(Berries)||quick.left(floor)!=Berries||floor.food!=food+1)return 129;
        if(!pickup(Berries)||quick.hot[1]!=Empty||floor.food!=food+2)return 130;
        if(!pickup(210)||quick.right(floor)!=210)return 131;
        if(!pickup(items::Yen)||quick.hot[2]!=Empty)return 132;
        if(!pickup(items::Base)||quick.hot[2]<items::InstanceBase||quick.units(floor,quick.hot[2])!=1)return 133;
        quick.hot.fill(Sword);quick.hot[5]=Empty;
        if(!pickup(207)||quick.hot[5]!=207)return 134;
        auto full=quick.hot;
        if(!pickup(206)||quick.hot!=full||quick.units(floor,206)!=1)return 135;
        floor.food=food;
    }
    {
        auto guide=archery::Flight::fire({0,5,0},0,0,1);
        Bag archer;
        if(!archer.rpgItems.grant(items::Bow)||archer.canDrawBow()||archer.spendArrow())return 141;
        archer.hot[0]=items::Bow;archer.hot[1]=items::Arrow;
        if(!archer.rpgItems.grant(items::Arrow,1)||!archer.canDrawBow()||!archer.spendArrow())return 142;
        if(archer.hot[1]!=Empty||archer.hot[0]!=items::Bow||archer.spendArrow())return 143;
        for(float h:{.92f,1.38f,1.62f}){
            auto aimed=archery::Flight::fire({0,5,0},.75f,.3f,1,h);
            if(std::abs(aimed.start.y-(5+h))>.0001f||std::abs(aimed.direction().y+std::sin(.3f))>.0001f)return 144;
        }
        auto shot=guide;
        auto weak=archery::Flight::fire({0,5,0},0,0,.2f);
        if(weak.velocity.z>=shot.velocity.z||weak.damage()>=shot.damage())return 136;
        if(shot.point(.5f).y>=shot.start.y||shot.direction().z<.99f)return 137;
        floor.mobs={{0,5,6,0,20}};
        int hit=-1;
        for(int i=0;i<60&&shot.active;++i){
           int expected=guide.step(floor);hit=shot.step(floor);
           if(hit!=expected||shot.position.y!=guide.position.y)return 138;
        }
        if(hit!=0||shot.active)return 139;
        floor.mobs.clear();
    }
    body::Injuries wounds;
    wounds.hurt(body::Legs,5,20);wounds.hurt(body::Arms,4,20);
    if(wounds.movement()>=1||wounds.grip()>=1||!wounds.mark(.27f,0))return 112;
    wounds.tick(121);if(wounds.movement()!=1||wounds.grip()!=1)return 113;
    Bag load;load.syncStorage(floor);
    if(load.grantRpg(floor,210,80)||!load.grantRpg(floor,210,10))return 114;
    if(load.grantRpg(floor,210,55)||load.rpgItems.count(210)!=10)return 115;
    if(physical(Magic).kg||Load{0,37}.fits()||Load{25,0}.fits())return 116;
    std::vector<Drop> objects{{Berries,1,{0,6,2}},{Sword,1,{0,6,4}}};
    if(psi::pick(floor,objects,{0,6,0},{0,0,1})!=0)return 117;
    auto& obj=objects[0];obj.lifted=true;obj.age=2;
    for(int k=0;k<120;k++)psi::pull(obj,floor,{1,7,2},216,1.f/120);
    if(psi::length(psi::diff(obj.p,{1,7,2}))>.02f)return 118;
    updateDrops(floor,objects,{1,7,2},.05f,&load);
    if(objects.size()!=2||obj.p.y<6.95f)return 119;
    obj.lifted=false;obj.vx=3;updateDrops(floor,objects,{8,8,8},.1f,&load);
    if(obj.vy>=0||obj.p.x<=1)return 120;
    floor.mobs={{0,5,1,0,20}};
    obj.age=0;obj.previous={0,6,0};obj.p={0,6,2};obj.vz=12;obj.thrown=true;
    auto collision=psi::hit(obj,floor);
    if(collision.target!=0||collision.damage<=0||psi::hit(obj,floor).target!=-1)return 121;
 }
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
 t.creative=true;m.attack=0;hp=t.health;
 updateMobs(t,{m.x,m.y,m.z},.1f);
 if(m.attack>0||t.health!=hp)return 140;
 for(int i=0;i<20;++i)updateMobs(t,{4,5,6},.1f);if(t.health!=hp)return 14;
 m.hp=0;for(int i=0;i<210;++i)updateMobs(t,{4,5,6},.1f);if(m.hp<=0)return 15;
 std::vector<Drop> drops;t.creative=false;t.stock[Stone]=voxel::Units;
 if(!dropSelected(t,drops,Stone,{.5f,5,2.5f},0)||t.stock[Stone]!=0||drops.size()!=1)return 16;
 for(int i=0;i<30;++i)updateDrops(t,drops,{.5f,5,3.7f},.05f);
 if(!drops.empty()||t.stock[Stone]!=voxel::Units)return 17;
 {
    Bag pack;Vec pos{.5f,5,2.5f};
    if(!dropSelected(t,drops,Pick,pos,0,&pack)||pack.usable(t,Pick)||dropSelected(t,drops,Pick,pos,0,&pack))return 105;
    std::stringstream saved;pack.save(saved);Bag loaded;
    if(!loaded.load(saved)||loaded.usable(t,Pick))return 106;
    for(int i=0;i<30;++i)updateDrops(t,drops,pos,.05f,&loaded);
    if(drops.size()!=1)return 107;
    updateDrops(t,drops,{.5f,5,4.4f},.05f,&loaded);
    if(!drops.empty()||loaded.usable(t,Pick)!=Pick)return 108;
    int coat=gearId(16,1,0);loaded.collect(coat);
    if(!dropSelected(t,drops,coat,pos,0,&loaded)||loaded.units(t,coat))return 109;
    if(dropSelected(t,drops,Magic,pos,0,&loaded))return 110;
    if(fluid::attackCharge(.1f)!=0||fluid::attackCharge(.9f)!=1||std::abs(fluid::chargePower(1)-2.2f)>.001f)return 111;
 }
 std::cout<<"Exact face targeting, placement preview, micro placement, bag, NPC chase, survival damage and respawn passed\n";
}
