#pragma once
#include "Online.h"
#include "World.h"
namespace edw::net {
inline Action motion(const World& w){
    auto unit=[](float x){return uint8_t(std::clamp(x,0.f,1.f)*255+.5f);};
    Action a{uint8_t(w.evasion),unit(w.actionProgress()),unit(w.actionBlend),unit(w.lowProfile),unit(w.leftArm),unit(w.rightArm)};
    auto hand=[&](const fluid::Attack& h,uint8_t* out){
        out[0]=unit(h.time);out[1]=unit(h.charge);
        out[2]=unit(.5f+std::remainder(h.heading-w.facing,6.2831853f)/6.2831853f);
        out[3]=unit(.5f+h.pitch/3.1415926f);out[4]=unit(h.heldTime);
        out[5]=(h.active()?1:0)|(h.charging?2:0)|(h.spell?4:0);
    };
    hand(w.leftAttack,a.hands.data());hand(w.rightAttack,a.hands.data()+6);
    // Bit 3 is independent of attack phases, including when both hands are idle.
    if(w.combatMode)a.hands[5]|=8;
    return a;
}
inline void animate(World& w,const Action& a){
    w.combatMode=(a.hands[5]&8)!=0;
    w.evasion=fluid::Evasion(a.evasion<=3?a.evasion:0);
    w.actionTime=a.progress/255.f*fluid::duration(w.evasion);w.actionBlend=a.blend/255.f;
    w.lowProfile=a.low/255.f;w.leftArm=a.left/255.f;w.rightArm=a.right/255.f;
    w.actionX=std::sin(w.facing);w.actionZ=std::cos(w.facing);
    auto hand=[&](fluid::Attack& h,const uint8_t* in){
        h.cancel();if(!(in[5]&1))return;
        h.charging=(in[5]&2)!=0;h.spell=(in[5]&4)!=0;
        h.time=h.charging?-1.f:in[0]/255.f;h.charge=in[1]/255.f;
        h.heading=w.facing+(in[2]/255.f-.5f)*6.2831853f;
        h.pitch=(in[3]/255.f-.5f)*3.1415926f;h.heldTime=in[4]/255.f;
    };
    hand(w.leftAttack,a.hands.data());hand(w.rightAttack,a.hands.data()+6);
}
}
