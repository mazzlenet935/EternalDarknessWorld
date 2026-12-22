#include "ProceduralMotion.h"
#include "CombatMotion.h"
#include <iostream>
#include <cstdlib>
using namespace edw;
static void check(bool b,const char* msg){if(!b){std::cerr<<msg<<'\n';std::exit(1);}}
int main(int argc,char** argv){
    constexpr float dt=1.f/120;
    World w(true);appearance::Appearance a;
    Input l{};l.cast=true;w.step(l,dt);
    check(w.leftAttack.active()&&!w.rightAttack.active()&&!w.leftAttack.spell,"left quick physical attack only");
    int left=0,right=0;
    auto neutral=procedural::solve(World{},a);
    for(int i=0;i<14;++i){w.step({},dt);left+=w.leftImpact;}
    auto lp=procedural::solve(w,a);
    auto extension=[&](const lowpoly::Matrices& m,int shoulder,int elbow){return -procedural::unit(blank::sub(procedural::pivot(m,elbow,a),procedural::pivot(m,shoulder,a))).z;};
    check(extension(lp,15,16)>extension(neutral,15,16)+.45f&&extension(lp,21,22)<.5f,"left strike uses left shoulder only");
    for(int i=0;i<80;++i){w.step({},dt);left+=w.leftImpact;right+=w.rightImpact;}
    check(left==1&&right==0,"left impact once");
    Input r{};r.attack=true;w.step(r,dt);
    check(w.rightAttack.active()&&!w.leftAttack.active(),"right independent");
    for(int i=0;i<80;++i){w.step({},dt);right+=w.rightImpact;}
    check(right==1,"right impact once");
    Input both{};both.cast=both.attack=both.holdLeft=both.holdRight=true;both.spellLeft=both.spellRight=true;
    w.step(both,dt);both.cast=both.attack=false;
    for(int i=0;i<120;++i){w.step(both,dt);check(!w.leftImpact&&!w.rightImpact,"hold charges, no premature hit");}
    check(w.leftAttack.charge>.99f&&w.rightAttack.charge>.99f&&w.leftAttack.spell&&w.rightAttack.spell,"both hands full charged spell");
    int impact=0;for(int i=0;i<90;++i){w.step({},dt);impact+=w.leftImpact+w.rightImpact;}
    check(impact==2,"release both once");
    Input peace=both;peace.peaceful=true;peace.cast=peace.attack=true;w.step(peace,dt);
    check(!w.leftAttack.active()&&!w.rightAttack.active(),"peaceful disables combat");
    fluid::MagicBolt quick,charged;quick.fire(w,0,0,0,-1);charged.fire(w,0,0,1,1);
    check(quick.pos.x<w.player.x&&charged.pos.x>w.player.x&&charged.damage>quick.damage&&charged.speed>quick.speed&&charged.visual>quick.visual,"separate hands and charged spell");
    w.terrain->mobs.clear();voxel::Mob mob{};mob.x=w.player.x;mob.y=w.player.y;mob.z=w.player.z+3;mob.hp=20;w.terrain->mobs.push_back(mob);
    int hits=0;for(int i=0;i<80;++i){hits+=quick.step(*w.terrain,dt)>=0;hits+=charged.step(*w.terrain,dt)>=0;}
    check(hits==2,"both spells travel to target");
    if(argc>1){
        identity::Catalog bank(argv[1]);auto* slide=procedural::findMotion(&bank,"Running Slide");
        check(slide&&slide->tracks.size()==17&&slide->length>1.5f,"retargeted FBX clip in bank");
        auto first=slide->sample(0),mid=slide->sample(.45f);
        check(mid[2].position.y<first[2].position.y-5.f,"real slide lowers pelvis");
        check(std::abs(mid[36].rotation.x-first[36].rotation.x)>5.f,"actual authored leg motion");
        for(auto b:{0u,1u,5u,6u}){
            a.body=b;World crouch(true);crouch.crouchBlend=1;
            auto* clip=procedural::findMotion(&bank,lowpoly::femaleBody(b)?"Default Girl sneak":"Default Boy sneak");
            auto expected=appearance::transforms(clip->sample(0),a);
            auto actual=procedural::solve(crouch,a,nullptr,&bank);
            check(procedural::length(blank::sub(procedural::pivot(actual,37,a),procedural::pivot(expected,37,a)))<.01f,"uses authored crouch knee");
        }
        World s(true);s.evasion=fluid::Evasion::Slide;s.actionTime=.5f;
        auto m=procedural::solve(s,a,nullptr,&bank);for(auto& bone:m)check(std::isfinite(bone.t.y),"slide pose finite");
    }
    std::cout<<"Both-hand fast and charged strikes, spell travel, peaceful gating and authored crouch/slide passed\n";
}
