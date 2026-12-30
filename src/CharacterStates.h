#pragma once
#include "CreatorUI.h"
namespace edw::states {
enum Action : size_t {Idle,Afk,Walk,Run,Crouch,Sneak,Jump,Fall,Fly,Slide,Roll,Dodge,Attack,Land,Count};
inline constexpr const char* labels[]={"IDLE","AFK","CAMINAR","CORRER","AGACHADO","AGACH. MOVER","SALTO","CAIDA","VOLAR","DESLIZAR","RODAR","ESQUIVAR","ATAQUE","ATERRIZAR"};
static_assert(std::size(labels)==Count&&Count==creator::actionCount);
inline Action choose(const World& w,float still){
    if(w.evasion==fluid::Evasion::Slide)return Slide;
    if(w.evasion==fluid::Evasion::Roll)return Roll;
    if(w.evasion==fluid::Evasion::Dodge)return Dodge;
    if(w.leftAttack.active()||w.rightAttack.active()||w.leftArm>.35f||w.rightArm>.35f)return Attack;
    if(w.flying)return Fly;
    if(!w.grounded)return w.vy>0?Jump:Fall;
    if(w.landingBlend>.25f)return Land;
    if(w.crouchBlend>.45f)return w.motionBlend>.12f?Sneak:Crouch;
    if(w.motionBlend>.12f)return w.runBlend>.5f?Run:Walk;
    return still>=30?Afk:Idle;
}
struct Player {
    float last=-1,still=0,elapsed=0,yaw=0,pitch=0;
    Action state=Count;
    size_t current=0;
    blank::Pose prior{},shown{};
    bool assigned=false;
    const blank::Pose* sample(const World& w,float now,const creator::Extras& e,const identity::Catalog& bank){
        float dt=now-last;
        if(last<0||dt<0||dt>.5f){still=0;state=Count;current=0;assigned=false;dt=0;}
        last=now;
        if(choose(w,0)==Idle&&std::abs(yaw-w.aimYaw)+std::abs(pitch-w.aimPitch)<.001f)still+=dt;
        else still=0;
        yaw=w.aimYaw;pitch=w.aimPitch;
        auto action=choose(w,still);
        auto id=e.actions[action];
        if(!id&&action==Afk)id=e.actions[Idle];
        if(!id&&action==Sneak)id=e.actions[Crouch];
        if(!id&&action==Fall)id=e.actions[Jump];
        if(!id||id>bank.motions.size()||!bank.motions[id-1].allowed(w.combatMode)){assigned=false;current=0;state=action;return nullptr;}
        if(current&&current<=bank.motions.size()&&!bank.motions[current-1].allowed(w.combatMode))assigned=false;
        if(current!=id||state!=action){prior=shown;elapsed=0;current=id;state=action;}
        else elapsed+=dt;
        const auto& clip=bank.motions[id-1];
        bool once=action==Jump||action==Land||action==Attack||action==Dodge||action==Roll||action==Slide;
        auto pose=clip.sample(once?std::min(elapsed,clip.length*.9999f):elapsed);
        if(!assigned)prior=pose;
        shown=blank::blend(prior,pose,std::min(1.f,elapsed*8.f));assigned=true;
        return &shown;
    }
};
}
