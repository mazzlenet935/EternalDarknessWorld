#include "Adventure.h"
#include <sstream>
#include <iostream>
using namespace edw;
using namespace edw::status;
int main(){
 auto st=rpg::Progression{}.stats();
 auto eq=[](float a,float b){return std::abs(a-b)<.001f;};
 State s;
 for(int i=0;i<Count;++i){s.clear();if(!s.apply(Id(i),Player)||!s.has(Id(i))||parse(definitions[i].key)!=i)return 1;}
 s.clear();s.apply(Stun);if(s.canAct()||s.canMove()||s.canAttack()||s.canSkill()||s.apply(Root))return 2;
 float hp=20;s.tick(2,hp,st);if(!s.canAct()||s.apply(Root))return 3;
 s.tick(2,hp,st);if(!s.apply(Root)||s.canMove()||!s.canAttack())return 4;
 s.clear();s.apply(Slow);s.apply(Confusion);if(!eq(s.movement(),-.6f))return 5;
 s.apply(ChiSeal);s.apply(Exhaust);if(s.canSkill()||s.chiRegen()!=0||!eq(s.staminaRegen(),.5f))return 6;
 s.apply(Disarm);if(s.canAttack())return 7;
 s.clear();s.apply(Bleed,Player);s.tick(.5f,hp,st);for(int i=0;i<4;++i)s.apply(Bleed,Player);
 auto step=s.tick(.5f,hp,st);if(s.effects[Bleed].stacks!=3||!eq(step.damage,1.95f)||step.sources[Bleed]!=Player||!eq(step.applied[Bleed],step.damage))return 8;
 s.clear();hp=20;s.apply(Burn);s.apply(Shield);auto shield=s.tick(1,hp,st);if(shield.damage!=0||!eq(s.value(Shield),5.2f))return 9;
 s.clear();s.apply(Burn);auto resist=st;resist.elementResist=50;hp=20;if(!eq(s.tick(1,hp,resist).damage,.4f))return 10;
 s.clear();s.apply(Regen);hp=10;if(!eq(s.tick(1,hp,st).healing,.6f))return 11;
 s.apply(Weaken);s.apply(Vulnerable);s.apply(Mark,Player);if(!eq(s.outgoing(),.75f)||!eq(s.incoming(Player),1.35f)||!eq(s.incoming(1),1.2f))return 12;
 s.clear(Group::Debuff);if(!s.has(Regen)||s.has(Mark))return 13;
 s.clear();ProcList procs;procs.add(Bleed,1);combat::Random rng;combat::Result hit;hit.missed=true;
 if(onHit(s,procs,hit,5,Player,st,rng)>=0)return 14;
 hit.missed=false;hit.parried=true;if(onHit(s,procs,hit,5,Player,st,rng)>=0)return 15;
 hit.parried=false;if(onHit(s,procs,hit,0,Player,st,rng)>=0||onHit(s,procs,hit,5,Player,st,rng)!=Bleed)return 16;
 std::stringstream stream;s.save(stream);State restored;if(!restored.load(stream)||!restored.has(Bleed)||restored.effects[Bleed].source!=Player)return 17;
 World w(true);auto& terrain=*w.terrain;adventure::populate(terrain);auto& m=terrain.mobs[0];m.hp=.2f;m.statuses.apply(Bleed,Player);int kills=0;float dot=0;
 adventure::updateMobs(terrain,{100,5,100},1,true,0,1,{},[&](size_t id){if(id==0)++kills;},[&](const Step& t){dot+=t.damage;});
 if(m.hp!=0||kills!=1||!eq(dot,.2f)||m.statuses.has(Bleed))return 18;
 adventure::updateMobs(terrain,{100,5,100},1,true,0,1,{},[&](size_t){++kills;});if(kills!=1)return 19;
 terrain.mobs[1].statuses.apply(Poison,Player);std::stringstream actors;adventure::saveActors(actors,terrain,s);State p;World w2(true);if(!adventure::loadActors(actors,*w2.terrain,p)||!p.has(Bleed)||w2.terrain->mobs.size()!=12||!w2.terrain->mobs[1].statuses.has(Poison))return 20;
 std::cout<<"19 states, control immunity, capped stacks, DoT, shields, resistance, hit gating, NPC defeat and persistence passed\n";
}
