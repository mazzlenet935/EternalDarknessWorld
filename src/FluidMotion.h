#pragma once
#include <algorithm>
#include <cmath>
namespace edw::fluid {
inline float smooth(float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);}
inline float approach(float current,float target,float rate,float dt){return current+(target-current)*(1.f-std::exp(-rate*dt));}
inline void accelerate(float& x,float& z,float tx,float tz,float maxDelta){
    float dx=tx-x,dz=tz-z,n=std::hypot(dx,dz);
    if(n<=maxDelta||n<1e-6f){x=tx;z=tz;}else{x+=dx*maxDelta/n;z+=dz*maxDelta/n;}
}
enum class Evasion{None,Roll,Dodge,Slide};
inline float duration(Evasion a){switch(a){case Evasion::Roll:return .64f;case Evasion::Dodge:return .30f;case Evasion::Slide:return 1.25f;default:return 1.f;}}
inline float actionSpeed(Evasion a,float p){
    switch(a){case Evasion::Roll:return 6.6f*(1.f-.55f*p);case Evasion::Dodge:return 8.3f*(1.f-.65f*p);case Evasion::Slide:return 7.8f*(1.f-p*.85f);default:return 0;}
}
inline float attackCharge(float held){return std::clamp((held-.16f)/.72f,0.f,1.f);}
inline float chargePower(float charge){return 1.f+1.2f*charge;}
// Each hand contributes at most one full charge to a single projectile.
// Releasing one hand banks its contribution until the final release.
struct ProjectileCharge {
    struct Hand {
        bool held=false;
        float seconds=0;
        float value()const{return attackCharge(seconds);}
        void update(float dt,bool press,bool release){
            if(press)held=true;
            if(held)seconds=std::min(1.f,seconds+dt);
            if(release)held=false;
        }
    } left,right;
    void reset(){*this=ProjectileCharge{};}
    bool active()const{return left.held||right.held;}
    float total()const{return left.value()+right.value();}
    float speed(float base)const{return base*std::sqrt(chargePower(total()));}
    bool update(float dt,bool pressL,bool releaseL,bool pressR,bool releaseR){
        bool started=active()||pressL||pressR;
        left.update(dt,pressL,releaseL);
        right.update(dt,pressR,releaseR);
        return started&&!active();
    }
};
struct Attack{
    float time=-1,charge=0,heading=0,pitch=0,heldTime=0;
    bool impacted=false,charging=false,spell=false,previousHeld=false;
    float pendingTap=0;
    bool active()const{return charging||time>=0;}
    void cancel(){pendingTap=0;time=-1;charge=heldTime=0;impacted=charging=false;previousHeld=false;}
    float hitTime()const{return .12f+.07f*charge;}
    float total()const{return .35f+.18f*charge;}
    bool step(bool request,bool held,bool useSpell,bool allowed,float yaw,float aim,float dt){
        if(!allowed){cancel();return false;}
        bool start=request||(!previousHeld&&held);previousHeld=held;
        if(start&&!active()){
            charging=true;heldTime=charge=0;spell=useSpell;heading=yaw;pitch=aim;impacted=false;
        }
        if(charging){
            heading=yaw;pitch=aim;heldTime+=dt;
            charge=attackCharge(heldTime);
            if(!held){charging=false;time=0;}
        }
        if(time>=0){
            time+=dt;
            if(!impacted&&time>=hitTime()){impacted=true;return true;}
            if(time>=total())time=-1;
        }
        return false;
    }
    float extend()const{
        if(charging)return 0;
        if(time<0)return 0;
        if(time<hitTime())return smooth(time/hitTime());
        return 1-smooth((time-hitTime())/(total()-hitTime()));
    }
    float weight()const{
        if(charging)return smooth(heldTime/.10f);
        return time<0?0:std::max(smooth(heldTime/.10f),smooth(time/.055f))*(1-smooth((time-hitTime())/(total()-hitTime())));
    }
};
}

