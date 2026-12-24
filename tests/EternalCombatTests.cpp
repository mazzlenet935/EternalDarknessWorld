#include "Adventure.h"
#include <iostream>
using namespace edw;
using namespace edw::combat;
int main(){
 auto a=rpg::Progression{}.stats(),d=a;
 Rolls ordinary{0,1,1,1}, lucky{0,0,1,1};
 auto eq=[](float x,float y){return std::abs(x-y)<.001f;};
 if(!eq(resolve(5,School::Physical,a,d,ordinary).damage,5))return 1;
 if(!eq(resolve(5,School::Physical,a,d,lucky).damage,10))return 2;
 if(!resolve(5,School::Physical,a,d,{.99f,0,0,0}).missed)return 3;
 d.defense=100;d.physicalResist=20;
 if(!eq(resolve(5,School::Physical,a,d,ordinary).damage,2))return 4;
 if(!eq(resolve(5,School::Chi,a,d,ordinary).damage,5))return 5;
 d.elementResist=40;if(!eq(resolve(5,School::Fire,a,d,ordinary).damage,3))return 6;
 a.penetration=50;if(!eq(resolve(5,School::Physical,a,d,ordinary).damage,5*2.f/3*.8f))return 7;
 d=a=rpg::Progression{}.stats();
 Guard g;auto hit=resolve(5,School::Physical,a,d,ordinary,true,true,&g);
 if(!hit.blocked||!eq(hit.damage,2.5f)||!eq(g.value,75)||!eq(hit.staminaCost,7.5f))return 8;
 auto rear=resolve(5,School::Physical,a,d,ordinary,false,true,&g);
 if(rear.blocked||!eq(rear.damage,5)||!eq(g.value,75))return 9;
 auto parry=resolve(5,School::Physical,a,d,{0,1,0,1},true,true,&g);
 if(!parry.parried||!eq(parry.damage,.75f))return 10;
 g.value=2;auto broken=resolve(5,School::Physical,a,d,ordinary,true,true,&g);
 if(!broken.guardBroken||g.ready()||g.broken!=3)return 11;
 if(resolve(5,School::Physical,a,d,ordinary,true,true,&g).blocked)return 12;
 g.tick(3,false);if(!g.ready()||!eq(g.value,25))return 13;
 g.tick(1,false);if(!eq(g.value,33))return 14;
 if(resolve(5,School::Physical,a,d,ordinary,true,true,&g,2).blocked)return 15;
 if(!frontal(0,0,1)||frontal(0,0,-1)||frontal(0,1,0))return 16;
 d.blockRate=100;if(!resolve(5,School::Physical,a,d,{0,1,1,0},true).blocked)return 17;
 if(resolve(5,School::Chi,a,d,{0,1,0,0},true,true,&g).blocked)return 18;
 d.criticalResist=10;if(resolve(5,School::Physical,a,d,lucky).critical)return 19;
 World w(true);auto& t=*w.terrain;t.creative=false;t.mobs.push_back({.5f,5,1.5f,0,20,3});
 int calls=0;float hp=t.health;adventure::updateMobs(t,{.5f,5,.5f},.1f,false,0,1,[&](size_t,float base){++calls;if(base>0)t.health-=base;});
 if(calls!=1||!eq(hp-t.health,2))return 20;
 adventure::updateMobs(t,{.5f,5,.5f},.1f,false,0,1,[&](size_t,float){++calls;});if(calls!=1)return 21;
 std::cout<<"Damage schools, hit/critical, defense, penetration, directional block, parry, guard break, NPC callback passed\n";
}
