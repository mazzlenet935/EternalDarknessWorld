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
inline float duration(Evasion a){switch(a){case Evasion::Roll:return .64f;case Evasion::Dodge:return .30f;case Evasion::Slide:return .78f;default:return 1.f;}}
inline float actionSpeed(Evasion a,float p){
    switch(a){case Evasion::Roll:return 6.6f*(1.f-.55f*p);case Evasion::Dodge:return 8.3f*(1.f-.65f*p);case Evasion::Slide:return 7.8f*(1.f-p*.85f);default:return 0;}
}
struct Attack{
    float time=-1,buffer=0,heading=0,pitch=0;bool impacted=false;
    bool active()const{return time>=0;}
    void cancel(){time=-1;buffer=0;impacted=false;}
    // Input is edge-triggered; a single queued press may begin after recovery.
    bool step(bool request,bool allowed,float yaw,float aim,float dt,float windup,float total){
        if(!allowed){cancel();return false;}
        if(request)buffer=.24f;
        if(!active()&&buffer>0){time=0;buffer=0;heading=yaw;pitch=aim;impacted=false;}
        bool impact=false;
        if(active()){time+=dt;if(!impacted&&time>=windup){impacted=true;impact=true;}if(time>=total)time=-1;}
        buffer=std::max(0.f,buffer-dt);return impact;
    }
    float pose(float prep,float hit,float end)const{
        if(!active())return 0;
        if(time<prep)return -smooth(time/prep);
        if(time<hit)return -1+2*smooth((time-prep)/(hit-prep));
        return 1-smooth((time-hit)/(end-hit));
    }
};
}
