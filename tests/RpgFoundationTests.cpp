#include "RpgFoundation.h"
#include "Adventure.h"
#include "Camp.h"
#include <sstream>
#include <iostream>
#include <cstdlib>
using namespace edw;
void check(bool b,const char* m){if(!b){std::cerr<<m<<'\n';std::exit(1);}}
int main(){
 rpg::Progression p;check(p.level==1&&p.cheng()=="Losing Self 1"&&p.points==0,"initial level");
 p.sync(10);check(p.level==2&&p.points==4&&p.mastery==1,"level rewards");
 check(p.allocate(rpg::Strength,1)&&p.allocate(rpg::Essence,1)&&p.allocate(rpg::Constitution,1),"spend chi");
 auto a=p.stats();check(a.damage>1&&a.chiMax>100&&a.healthMax>20&&a.staminaMax>100,"attribute stats");
 check(p.allocate(rpg::Strength,-1)&&p.points==2&&!p.allocate(rpg::Strength,-1),"refund and minimum");
 p.sync(120);check(p.level==12&&p.gateReady()&&p.cheng()=="Losing Self 12","gate caps level");
 p.sync(500);check(p.level==12&&p.gateReady(),"no gate bypass");
 check(p.ascend()&&p.level==13&&p.cheng()=="Gathering Chi 1"&&p.mastery==14,"ascension");
 p.sync(510);check(p.level==14,"xp after ascension");
 std::stringstream ss;p.save(ss);rpg::Progression q;check(q.load(ss)&&q.points==p.points&&q.attributes==p.attributes&&q.level==p.level,"persist attributes and rewards");
 std::stringstream malformed("EDW_RPG_1 2 999 1 0 10 1 1 1 1 1");check(!q.load(malformed),"reject forged budget");
 for(int i=0;i<30;++i){q.earn(3000);q.ascend();}
 check(q.level==300&&q.fraction()==1&&!q.ascend(),"maximum rank");
 World w(true);auto& t=*w.terrain;auto st=p.stats();w.vitals.configure(st.chiMax,st.staminaMax,st.chiRegen,st.staminaRegen);w.vitals.refill();t.health=st.healthMax;
 std::stringstream v;w.vitals.save(v);PlayerVitals restored;check(restored.load(v),"load expanded vitals");restored.configure(st.chiMax,st.staminaMax,st.chiRegen,st.staminaRegen);check(restored.mana==st.chiMax&&restored.energy==st.staminaMax,"dynamic max survives save");
 std::stringstream worldSave;t.save(worldSave);voxel::Terrain restoredTerrain;check(restoredTerrain.load(worldSave)&&restoredTerrain.health==st.healthMax,"expanded health survives save");
 t.set({0,5,0},voxel::Stone);t.xp=100;adventure::Bag bag;bag.addBackpack();camp::Camp c;architecture::Editor e;adventure::populate(t);
 World fresh(true);*w.terrain=std::move(*fresh.terrain);fresh.terrain=std::move(w.terrain);w=std::move(fresh);bag={};c={};e={};p={};c.sync(t);
 check(&t==w.terrain.get()&&t.get({0,5,0})==voxel::Air&&t.xp==0&&t.health==20&&bag.backpacks==1&&!c.active&&p.level==1&&t.mobs.empty(),"full reset keeps reference and clears progression");
 std::cout<<"RPG progression, Cheng gates, spending, dynamic resource saves and reset passed\n";
}
