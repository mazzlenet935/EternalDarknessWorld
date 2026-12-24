#include "SpiritualCore.h"
#include "RpgWindow.h"
#include "Adventure.h"
#include <sstream>
#include <iostream>
#include <cstdlib>
using namespace edw;
void check(bool b,const char* m){if(!b){std::cerr<<m<<'\n';std::exit(1);}}
int main(){
 rpg::SpiritualCore core;rpg::Progression p;PlayerVitals v;auto st=p.stats();v.configure(st.chiMax,st.staminaMax,st.chiRegen,st.staminaRegen);
 check(st.chiRegen==1&&st.staminaRegen==5,"9D base regeneration");
 core.dealt(20,20);check(core.rage>0&&core.rage<2&&!core.raging(),"actual outgoing gain");
 core.hurt(60,20,true);check(core.raging()&&core.outgoing()==1.5f&&core.incoming()==.75f,"automatic rage activation");
 core.dealt(999,20);check(core.rageTime==10,"no prolongation");
 for(int i=0;i<101;++i)core.tick(.1f,true);
 check(!core.raging()&&core.rage==0,"rage expires");
 core.hurt(1,20,false);check(core.rage==0&&core.heal(10,20,1,.1f,true)==10,"hazard delays healing but grants no rage");
 for(int i=0;i<51;++i)core.tick(.1f,true);
 check(core.heal(10,20,1,.1f,true)>10&&core.heal(10,20,1,.1f,false)==10,"health recovery conditions");
 p.earn(120);check(p.gateReady(),"cheng gate");
 check(!core.toggleMeditation(false)&&core.toggleMeditation(true),"eligibility");
 v.mana=20;for(int i=0;i<40;++i)core.cultivate(.1f,true,p,v);
 check(p.level==12&&core.cultivationTime==0&&v.mana>20,"low chi restores before ritual");
 v.mana=100;for(int i=0;i<39;++i)core.cultivate(.1f,true,p,v);
 core.hurt(1,20,false);check(!core.meditating&&core.cultivationTime==0&&p.level==12,"interrupted ascension");
 core.toggleMeditation(true);bool complete=false;for(int i=0;i<81;++i)complete|=core.cultivate(.1f,true,p,v);
 check(complete&&p.level==13&&v.mana<80&&p.points==50&&p.mastery==14,"ritual pays chi and rewards exactly once");
 core.hurt(10,20,true);std::stringstream s;core.save(s);rpg::SpiritualCore next;check(next.load(s)&&next.rage==core.rage&&next.healthDelay==5&&!next.meditating,"rage persistence without meditation bypass");
 next.tick(.1f,false);check(next.rage==0&&next.healthDelay==0,"creative clears rage");
 rpg::FloatingBag f;f.open=true;check(f.x>850&&f.x+f.Width<=f.CanvasW,"default window clear of equipped hands");
 check(std::abs(f.localX(640,1280)-836)<.001f&&std::abs(f.localY(360,720)-470.5f)<.001f,"scaled center mapping");
 f.start(f.x+20,f.y+20);f.move(-100,9999);check(f.x==0&&f.y==f.CanvasH-f.Height,"floating window clamped");f.close();check(!f.open&&!f.dragging,"close");
 adventure::Bag bag;World w(true);bag.syncStorage(*w.terrain);int sword=bag.storageIndex(adventure::Sword);check(sword>=0,"sword storage");
 bag.equipShortcut(0,adventure::Sword);check(bag.left(*w.terrain)==adventure::Sword&&bag.hot[5]==0,"equip sword in left hand without duplicate shortcut");
 int shirt=adventure::gearId(0,1,0),old=adventure::gearId(0,2,1);bag.collect(shirt);check(bag.replaceClothing(shirt,old)&&bag.units(*w.terrain,old)==1&&bag.units(*w.terrain,shirt)==0,"equip shirt and return previous");
 std::cout<<"Rage, damage delay, cultivation, resource recovery and floating inventory passed\n";
}
