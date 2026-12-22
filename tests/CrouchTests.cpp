#include "ProceduralMotion.h"
#include <iostream>
#include <cstdlib>
using namespace edw;
using namespace edw::procedural;
static void check(bool b,const char* message){if(!b){std::cerr<<message<<'\n';std::exit(1);}}
static float kneeForward(const lowpoly::Matrices& m,const appearance::Appearance& a,int hip){
    Vec h=pivot(m,hip,a),k=pivot(m,hip+1,a),f=pivot(m,hip+2,a);
    Vec axis=unit(blank::sub(f,h)),offset=blank::sub(k,h);
    // Knee must be in front of the hip-to-ankle axis (authored -Z).
    return -blank::sub(offset,blank::mul(axis,dot(offset,axis))).z;
}
int main(){
    constexpr float dt=1.f/120;
    World w(true);appearance::Appearance a;
    w.grounded=false;w.airBlend=1;
    auto air=solve(w,a);
    check(kneeForward(air,a,36)>.5f&&kneeForward(air,a,39)>.5f,"airborne knee flexion");
    w.grounded=true;w.airBlend=0;
    auto initial=solve(w,a);
    Input crouch{};crouch.crouch=true;
    for(int i=0;i<120;++i)w.step(crouch,dt);
    check(w.crouchBlend>.99f&&w.bodyHeight()<1.23f,"crouch height");
    auto pose=solve(w,a);
    check(pivot(initial,4,a).y-pivot(pose,4,a).y>6.f,"lowered torso");
    check(kneeForward(pose,a,36)>1&&kneeForward(pose,a,39)>1,"crouch knees forward");
    for(int hip:{36,39})check(std::abs(pivot(pose,hip+2,a).y-pivot(initial,hip+2,a).y)<1.f,"feet remain planted");
    // A ceiling occupying the upper quarter of the second block fits crouching but not standing.
    w.terrain->set({0,6,0},voxel::Stone);
    auto& ceiling=w.terrain->matter[{0,6,0}];ceiling.reset();
    for(int x=0;x<16;++x)for(int z=0;z<16;++z)for(int y=8;y<16;++y)ceiling.set(voxel::idx(x,y,z));
    check(!w.collides(w.player.x,w.player.y,w.player.z),"crouch fits under partial ceiling");
    check(w.collides(w.player.x,w.player.y,w.player.z,World::StandingHeight),"standing blocked");
    for(int i=0;i<120;++i)w.step({},dt);
    check(w.crouchBlend>.25f&&w.bodyHeight()<1.51f,"cannot stand into ceiling");
    w.terrain->set({0,6,0},voxel::Air);
    for(int i=0;i<120;++i)w.step({},dt);
    check(w.crouchBlend==0,"stand after clearance");
    World walk(true),sneak(true);Input move{};move.forward=1;Input slow=move;slow.crouch=true;slow.sprint=true;
    for(int i=0;i<120;++i){walk.step(move,dt);sneak.step(slow,dt);}
    check(sneak.player.z<walk.player.z-1.f,"crouch movement slower even with sprint");
    sneak.flying=true;for(int i=0;i<120;++i)sneak.step(slow,dt);
    check(sneak.crouchBlend==0,"flight Ctrl not crouch");
    std::cout<<"Forward anatomical knee flexion, planted crouch, reduced speed, ceiling clearance and flight passed\n";
}
