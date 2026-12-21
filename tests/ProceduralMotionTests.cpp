#include "ProceduralMotion.h"
#include <iostream>
using namespace edw;
using namespace edw::procedural;
int main(){
    World w(true);appearance::Appearance a;
    auto rest=solve(w,a);auto neutral=aimDirection(w);
    w.leftArm=1;w.rightArm=0;w.aimYaw=.37f;w.aimPitch=.43f;
    auto left=solve(w,a);auto dir=aimDirection(w);
    auto aimDot=[&](const lowpoly::Matrices& m,int s,int e){return dot(unit(blank::sub(pivot(m,e,a),pivot(m,s,a))),dir);};
    if(aimDot(left,15,16)<.97f||aimDot(left,21,22)>.7f)return 1;
    w.leftArm=0;w.rightArm=1;auto right=solve(w,a);if(aimDot(right,21,22)<.97f||aimDot(right,15,16)>.7f)return 2;
    w.leftArm=w.rightArm=1;auto both=solve(w,a);if(aimDot(both,15,16)<.97f||aimDot(both,21,22)<.97f)return 3;
    float phase=w.gaitPhase;for(int i=0;i<120;++i)w.step({1,0,0,false,false,0,false,false},1.f/120);
    if(w.gaitPhase==phase||w.motionBlend<.8f||w.leftArm>.01f||w.rightArm>.01f)return 4;
    auto walk=solve(w,a);for(auto& m:walk)if(!std::isfinite(m.t.x)||!std::isfinite(m.t.y)||!std::isfinite(m.t.z))return 5;
    float l=length(blank::sub(pivot(walk,37,a),pivot(walk,36,a))),r=length(blank::sub(pivot(rest,37,a),pivot(rest,36,a)));
    if(std::abs(l-r)>.02f)return 6;
    // No gait advancement if the movement is blocked.
    w.player={.5f,5.f,47.65f};phase=w.gaitPhase;for(int i=0;i<12;++i)w.step({1,0,0,false,false},1.f/120);if(std::abs(w.gaitPhase-phase)>.01f)return 7;
    std::cout<<"Independent camera-directed arms, smooth release, procedural stride and leg IK passed\n";
}
