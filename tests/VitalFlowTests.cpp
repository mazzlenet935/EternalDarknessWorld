#include "Adventure.h"
#include "CameraMotion.h"
#include "CombatMotion.h"
#include <sstream>
#include <iostream>
#include <cstdlib>
using namespace edw;
static void check(bool b,const char* msg){if(!b){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){
    constexpr float dt=1.f/120;
    World w(true);adventure::Bag bag;
    bag.select(5);check(bag.held(*w.terrain)==adventure::Sword&&!adventure::canPlaceWith(*w.terrain,bag.held(*w.terrain))&&!adventure::canMineWith(bag.held(*w.terrain)),"sword cannot mine or place");
    bag.select(6);check(!adventure::canPlaceWith(*w.terrain,bag.held(*w.terrain))&&adventure::canFightWith(bag.held(*w.terrain)),"orb cannot place");
    bag.select(2);check(adventure::canPlaceWith(*w.terrain,bag.held(*w.terrain)),"selected block can place");
    w.terrain->creative=false;w.terrain->stock[voxel::Grass]=0;
    check(bag.held(*w.terrain)==adventure::Empty&&!adventure::canPlaceWith(*w.terrain,bag.held(*w.terrain)),"empty stock is empty hand");
    w.terrain->stock[voxel::Grass]=voxel::Units;check(bag.held(*w.terrain)==voxel::Grass,"stock restores held block");
    bag.nextTool();check(bag.item()==adventure::Pick&&adventure::toolFor(bag.item())==1,"tool shortcut selects actual slot");
    bag.clearSelected();check(bag.item()==adventure::Empty,"clear slot");
    fluid::CameraRig rig;auto mode=fluid::CameraMode::Behind;
    rig.update(w,6.38f,fluid::cameraDirection(mode,0,0),dt);
    auto back=rig.view(w,mode,0,0);check(back.eye.z<w.player.z-4,"behind camera");
    mode=fluid::nextCamera(mode);auto front=rig.view(w,mode,0,0);check(front.eye.z>w.player.z+4,"front camera");
    w.terrain->set({0,6,1},voxel::Stone);front=rig.view(w,mode,0,0);check(front.eye.z<w.player.z+1,"front obstruction");
    mode=fluid::nextCamera(mode);auto first=rig.view(w,mode,0,0);check(first.eye.z==w.player.z&&first.target.z>first.eye.z,"first-person eye and aim");
    check(fluid::nextCamera(mode)==fluid::CameraMode::Behind,"three view cycle");
    World c(true);Input slide{};slide.dodge=true;c.step(slide,dt);check(!c.evading(),"C not running no slide");
    Input run{};run.forward=1;run.sprint=true;for(int i=0;i<100;++i)c.step(run,dt);
    check(c.vitals.energy<100,"sprint uses energy");
    run.dodge=true;c.step(run,dt);check(c.evasion==fluid::Evasion::Slide,"running C slides");
    World a(true);Input roll{};roll.roll=true;a.step(roll,dt);check(a.evasion==fluid::Evasion::Roll&&a.player.z<.5f&&a.vitals.energy<86.f,"X back-roll dodge costs energy");
    World m(true);Input spell{};spell.cast=true;spell.spellLeft=true;m.step(spell,dt);
    for(int i=0;i<20;++i)m.step({},dt);
    check(m.vitals.mana<91.f&&m.vitals.energy==100.f,"spell consumes mana");
    m.vitals.mana=0;m.vitals.manaDelay=5;for(int i=0;i<60;++i)m.step({},dt);
    m.step(spell,dt);check(!m.leftAttack.active()&&!m.vitals.orbVisible(),"no phantom cast");
    bool rejected=m.insufficientMana;int impacts=0;for(int i=0;i<45;++i){m.step({},dt);rejected|=m.insufficientMana;impacts+=m.leftImpact;}
    check(rejected&&impacts==0,"not enough mana blocks impact");
    for(int i=0;i<1000;++i)m.step({},dt);check(m.vitals.mana>10,"mana regenerates");
    World caster;caster.vitals.chiMax=200;caster.vitals.mana=9;caster.vitals.manaDelay=10;
    check(!caster.vitals.orbVisible(),"hidden below five percent");
    caster.vitals.mana=10;check(caster.vitals.orbVisible(),"visible at five percent");
    caster.vitals.mana=21;Input hold{};hold.holdLeft=hold.spellLeft=true;
    for(int n=0;n<110;++n){caster.step(hold,dt);check(!caster.leftAttack.active()&&!caster.leftImpact,"no unaffordable expansion");}
    caster.step({},dt);check(!caster.leftAttack.active(),"release denied");
    caster.vitals.mana=24;
    for(int n=0;n<110;++n)caster.step(hold,dt);
    check(caster.leftAttack.charge==1,"full charge");
    for(int n=0;n<40;++n)caster.step({},dt);
    check(caster.vitals.mana<.01f,"paid once");
    World dual;dual.vitals.mana=10;dual.vitals.manaDelay=5;Input both=spell;both.attack=both.spellRight=true;
    dual.step(both,dt);check(dual.leftAttack.active()&&!dual.rightAttack.active(),"reserve both hands");
    PlayerVitals v;v.mana=42;v.energy=17;std::stringstream f;v.save(f);PlayerVitals restored;check(restored.load(f)&&restored.mana==42&&restored.energy==17,"vitals persistence");
    std::cout<<"Selected item authority, camera cycle, unified dodge, C slide and resource costs passed\n";
}
