#include "ProceduralMotion.h"
#include "CameraMotion.h"
#include "CombatMotion.h"
#include "Adventure.h"
#include <iostream>
#include <cstdlib>
using namespace edw;
static void check(bool b,const char* m){if(!b){std::cerr<<m<<'\n';std::exit(1);}}
int main(){
    constexpr float dt=1.f/120;
    World w(true);Input move{};move.forward=1;
    w.step(move,dt);check(w.vz>0&&w.vz<.5f,"accelerates from rest");
    for(int i=0;i<120;++i)w.step(move,dt);
    check(w.vz>3.3f&&w.vz<3.5f,"walk speed");
    float z=w.player.z;w.step({},dt);check(w.player.z>z&&w.vz>2.5f,"inertia on release");
    for(int i=0;i<60;++i)w.step({},dt);check(std::hypot(w.vx,w.vz)<.001f,"decelerates to rest");
    Input roll=move;roll.roll=true;w.step(roll,dt);check(w.evasion==fluid::Evasion::Roll,"roll");
    bool immune=false;appearance::Appearance a;
    for(int i=0;i<90;++i){w.step(roll,dt);immune|=w.invulnerable();auto m=procedural::solve(w,a);for(auto& b:m)check(std::isfinite(b.t.y),"finite evasive pose");}
    check(immune&&!w.evading(),"one roll and brief invulnerability");
    for(int i=0;i<40;++i)w.step({},dt);
    Input dodge{};dodge.roll=true;z=w.player.z;w.step(dodge,dt);check(w.evasion==fluid::Evasion::Roll&&w.player.z<z,"neutral roll dodges back");
    for(int i=0;i<120;++i)w.step({},dt);
    Input run=move;run.sprint=true;for(int i=0;i<100;++i)w.step(run,dt);
    run.dodge=true;w.step(run,dt);check(w.evasion==fluid::Evasion::Slide,"C while sprinting slides");
    for(int i=0;i<220;++i)w.step(run,dt);check(!w.evading()&&w.crouchBlend<.05f,"slide resolves to standing without Ctrl");
    World wall(true);wall.terrain->set({0,5,1},voxel::Stone);wall.terrain->set({0,6,1},voxel::Stone);
    wall.step(roll,dt);for(int i=0;i<80;++i)wall.step({},dt);
    check(wall.player.z<.70f,"roll cannot pass through wall");
    World feet(true);for(int i=0;i<80;++i)feet.step(move,dt);
    check(feet.feet[0].ready&&feet.feet[1].ready,"independent foot contacts");
    int side=feet.feet[0].stance?0:1;
    for(int i=0;i<200&&(!feet.feet[side].stance||std::fmod(feet.gaitPhase+side*.5f,1.f)>.40f);++i)feet.step(move,dt);
    auto anchor=feet.feet[side].anchor;feet.step(move,dt);
    check(std::hypot(feet.feet[side].anchor.x-anchor.x,feet.feet[side].anchor.z-anchor.z)<.01f,"planted foot anchor");
    using Mode=fluid::CameraMode;
    fluid::CameraZoom zoom;
    Mode mode=Mode::Behind;
    check(zoom.wanted(mode)==4.6f,"default zoom");
    mode=zoom.wheel(mode,7*120);
    check(mode==Mode::Behind&&zoom.wanted(mode)==1.1f,"near third person");
    mode=zoom.wheel(mode,60);
    check(mode==Mode::Behind,"partial wheel input");
    mode=zoom.wheel(mode,60);
    check(mode==Mode::First&&zoom.wanted(mode)==0,"zoom to first person");
    mode=zoom.wheel(mode,-120);
    check(mode==Mode::Behind&&zoom.wanted(mode)==1.1f,"one step back to third person");
    mode=zoom.wheel(fluid::nextCamera(mode),-40*120);
    check(mode==Mode::Front&&zoom.wanted(mode)==12.1f,"front zoom limit");
    check(zoom.wheel(mode,30*120)==Mode::First,"front to first");
    World camera(true);fluid::CameraRig rig;rig.update(camera,6.38f,{0,0,1},dt);check(rig.distance>4.5f,"clear camera");
    rig.update(camera,6.38f,{0,0,1},dt,zoom.wanted(mode));
    check(rig.distance>4.6f&&rig.distance<12.f,"gradual zoom out");
    auto farView=rig.view(camera,Mode::Behind,0,0);
    check(farView.target.z-farView.eye.z>4.6f,"view beyond old limit");
    camera.terrain->set({0,6,-1},voxel::Stone);rig.update(camera,6.38f,{0,0,1},dt);check(rig.distance<1.f,"camera retracts at wall");
    auto close=rig.distance;camera.terrain->set({0,6,-1},voxel::Air);rig.update(camera,6.38f,{0,0,1},dt);check(rig.distance>close&&rig.distance<2.f,"camera recovery smooth");
    World combat(true);combat.terrain->mobs.clear();voxel::Mob mob{};mob.x=.5f;mob.y=5;mob.z=2.5f;mob.hp=20;combat.terrain->mobs.push_back(mob);
    Input attack{};attack.attack=true;combat.step(attack,dt);check(!combat.rightImpact,"no instantaneous hit");
    int impacts=0;for(int i=0;i<90;++i){combat.step({},dt);impacts+=combat.rightImpact;}
    check(impacts==1,"one impact during strike window");
    check(fluid::hitTarget(combat,false,0,0)==0,"target in range");
    combat.terrain->set({0,6,1},voxel::Stone);combat.terrain->set({0,5,1},voxel::Stone);
    check(fluid::hitTarget(combat,false,0,0)<0&&fluid::hitTarget(combat,true,0,0)<0,"wall occludes combat");
    fluid::MagicBolt bolt;bolt.fire(combat,0,0);int hit=-1;
    for(int i=0;i<70;++i){int id=bolt.step(*combat.terrain,dt);if(id>=0)hit=id;}
    check(hit<0&&!bolt.active,"projectile stops at wall");
    combat.terrain->set({0,6,1},voxel::Air);combat.terrain->set({0,5,1},voxel::Air);
    bolt.fire(combat,0,0);check(bolt.step(*combat.terrain,dt)<0,"projectile takes time");
    for(int i=0;i<70;++i){int id=bolt.step(*combat.terrain,dt);if(id>=0)hit=id;}
    check(hit==0&&!bolt.active,"projectile impacts NPC once");
    std::cout<<"Fluid velocity, evasions, collision, foot contacts, camera and timed combat passed\n";
}
