#include "ProceduralMotion.h"
#include "InventoryPlane.h"
#include "CameraMotion.h"
#include <iostream>
using namespace edw;
using namespace edw::procedural;
int main(){
    {
        constexpr auto girl=locomotion(true),boy=locomotion(false);
        static_assert(girl.walk==2&&girl.run==3&&girl.fly==5&&girl.sneak==8&&girl.sneaking==9);
        static_assert(boy.walk==13&&boy.run==14&&boy.fly==16&&boy.sneak==18&&boy.sneaking==19);
        appearance::Appearance narrow,standard;
        narrow.morph[appearance::Waist]=.75f;narrow.morph[appearance::Hips]=.75f;
        for(int bone:{15,16,17,21,22,23})for(float y:{17.f,21.f,23.f}){
            Vec q{4.f,y,1.f};
            if(appearance::deform(q,narrow,bone).x!=appearance::deform(q,standard,bone).x)return 37;
        }
        World player(true);
        int impulses=0;
        for(int i=0;i<18;++i){
            bool jump=player.prepareJump(i==0,true,1.f/120);
            if(i==9&&player.takeoffBlend()<.99f)return 31;
            if(jump){if(i<10||i>13)return 32;++impulses;}
        }
        if(impulses!=1)return 33;
        player.grounded=false;
        if(!player.prepareJump(true,true,1.f/120))return 34;
        for(float aspect:{1.f,1.333f,1.778f,2.37f})for(float distance:{.02f,1.f,5.f,12.1f})
        for(auto mode:{fluid::CameraMode::First,fluid::CameraMode::Behind,fluid::CameraMode::Front}){
            fluid::CameraRig camera;camera.distance=distance;
            auto view=camera.view(player,mode,1.6f,.61f);
            for(float mx:{-1.f,.21f,1.f})for(float my:{-1.f,0.f,1.f}){
            spatial::Frame plane;
            plane.setup(view.eye,view.target,aspect,.63707f,mode==fluid::CameraMode::First,mx,my);
            for(float x:{-.97f,0.f,.90f,.97f})for(float y:{-.97f,0.f,.91f,.97f}){
                auto delta=blank::sub(plane.point(x,y),view.eye);
                float z=plane.dot(delta,plane.forward)*plane.tanY;
                float u=plane.dot(delta,plane.side)/(z*aspect),v=plane.dot(delta,plane.up)/z;
                if(std::abs(u)>=1||std::abs(v)>=1)return 35;
                auto mouse=plane.local(u,v);
                if(std::abs(mouse.first-x)>.0001f||std::abs(mouse.second-y)>.0001f)return 36;
            }
            }
        }
    }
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
