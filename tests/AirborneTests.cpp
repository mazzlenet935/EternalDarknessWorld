#include "World.h"
#include "NpcMotion.h"
#include <iostream>
#include <cstdlib>
using namespace edw;
void check(bool b,const char* m){if(!b){std::cerr<<m<<'\n';std::exit(1);}}
int main(int argc,char** argv){
 constexpr float dt=1.f/120;
 World w(true);float y=w.player.y,peak=y;
 w.step({0,0,0,false,true},dt);
 for(int i=0;i<150;++i){w.step({},dt);peak=std::max(peak,w.player.y);}
 check(peak-y>2.18f&&peak-y<2.23f,"2.2 m single jump");check(w.grounded,"landed");
 w.terrain->creative=false;w.step({0,0,0,false,true},dt);for(int i=0;i<67;++i)w.step({},dt);
 float apex=w.player.y;w.step({0,0,0,false,true},dt);check(w.airJumpUsed&&w.vy>7,"double jump");
 w.step({},dt);float vy=w.vy;w.step({0,0,0,false,true},dt);check(w.vy<vy,"no third jump");
 peak=w.player.y;for(int i=0;i<250;++i){w.step({},dt);peak=std::max(peak,w.player.y);}
 check(peak-apex>2.16f&&peak-apex<2.23f,"double jump height");check(w.grounded&&!w.airJumpUsed,"recharge on landing");check(w.terrain->health==20,"double jump landing on same level is safe");
 // Walk into a real two-block obstacle while jumping; top is Y=7.
 World b(true);b.player={.5f,5.f,.5f};b.terrain->set({0,5,1},voxel::Stone);b.terrain->set({0,6,1},voxel::Stone);
 for(int i=0;i<100;++i){b.step({1,0,0,false,i==0},dt);if(b.player.z>1.05f&&b.player.y>=6.97f)break;}
 check(b.player.z>1.05f&&b.player.y>=6.97f,"climb two blocks");
 World hold(true);for(int i=0;i<300;++i)hold.step({0,0,0,false,true},dt);check(hold.grounded,"held jump cannot repeat");
 World fly(true);fly.flying=true;fly.step({0,0,0,false,true},dt);check(fly.vy==0&&fly.player.y==5,"no jump impulse in flight");
 if(argc>1){identity::Catalog bank(argv[1]);
 for(bool female:{false,true})for(auto state:{npc::MotionState::Idle,npc::MotionState::Walk,npc::MotionState::Run,npc::MotionState::Attack})check(npc::clip(bank,female,state)!=nullptr,"imported NPC clip missing");
 npc::Animator a;const auto& p=a.update(&bank,true,npc::MotionState::Walk,0,.2f);auto expected=npc::clip(bank,true,npc::MotionState::Walk)->sample(.2f);
 check(std::abs(p[36].rotation.x-expected[36].rotation.x)<.001f,"authored NPC pose");a.update(&bank,true,npc::MotionState::Attack,.1f,.2f);check(a.state==npc::MotionState::Attack,"attack state");
 check(npc::choose(0,0,0)==npc::MotionState::Idle&&npc::choose(.5f,0,0)==npc::MotionState::Walk&&npc::choose(.5f,1,0)==npc::MotionState::Run,"NPC clip states");
 }
 std::cout<<"2.2m jump, two-block climb, double jump, held key protection and imported NPC motions passed\n";
}
