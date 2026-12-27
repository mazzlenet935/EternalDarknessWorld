#pragma once
#include "GarmentMaterials.h"
#include <array>
namespace edw::construction {
// Construction data is independent of render triangles. Stable IDs can be
// serialized by the future tailoring editor without changing material IDs.
enum class JointKind { Stitch, BeltLoop, Buckle, Rivet, Weld, Nail, Lashing, Mortar };
struct Joint { JointKind kind; float strength, compliance, clearance; };
inline constexpr Joint joint(JointKind k){
    switch(k){
    case JointKind::Stitch:return {k,.65f,.20f,.012f};
    case JointKind::BeltLoop:return {k,.85f,.12f,.023f};
    case JointKind::Buckle:return {k,1.f,.02f,.012f};
    case JointKind::Rivet:return {k,1.4f,.01f,.004f};
    case JointKind::Nail:return {k,1.1f,.07f,.007f};
    case JointKind::Lashing:return {k,.78f,.18f,.018f};
    case JointKind::Mortar:return {k,1.2f,.015f,.003f};
    default:return {k,1.8f,0,.001f};
    }
}
struct Region {int material=0;float integrity=1,wear=0;};
struct Resistance {float tensile,bend,cut,abrasion;};
inline Resistance resistance(int id){
    const auto& m=materials::get(id);
    if(m.shape==materials::Gem)return {2.f,1.f,2.5f,3.f};
    if(m.shape==materials::Plate)return {3.f+.25f*m.mass,1.f,3.f,2.5f};
    if(m.shape==materials::Block)return {2.f,.9f,1.4f,1.4f};
    return {.55f+.65f*m.mass,1.f-m.flexibility,.35f+.6f*m.mass,.45f+.6f*m.damping};
}
// Relative strain threshold metadata for future cut/tear events; no
// cosmetic damage is applied until a gameplay damage event is connected.
inline float jointIntegrity(const Region& a,const Region& b,JointKind kind){
    return std::min(a.integrity,b.integrity)*joint(kind).strength*std::min(resistance(a.material).tensile,resistance(b.material).tensile);
}
struct Waist {bool belt=false;float y=19.65f;static constexpr int loops=6;
    float pinDepth()const{return belt?1.2f:.65f;}
    float mobility(float restY)const{float t=std::clamp((y-restY)/pinDepth(),0.f,1.f);return t*t*(3-2*t);}
    static float angle(int i){return (i+.5f)*6.2831853f/loops;}
};
struct Hood {
    float angle=0,velocity=0,downTime=0,restoreTime=0,time=-1,slipTime=0;
    Vec lastPosition{},lastVelocity{};
    bool down=false,restoring=false;
    void reset(){*this=Hood{};}
    void step(float now,Vec position,float air,float wind,bool enabled){
        if(!enabled){reset();return;}
        float dt=now-time;
        if(time<0||dt<0||dt>.22f){time=now;lastPosition=position;lastVelocity={};return;}
        if(dt<1.f/120.f)return;
        time=now;
        Vec speed=blank::mul(blank::sub(position,lastPosition),1/dt);
        float acceleration=std::min(25.f,std::sqrt(materials::dot(blank::sub(speed,lastVelocity),blank::sub(speed,lastVelocity)))/dt);
        lastPosition=position;lastVelocity=speed;
        if(restoring){
            restoreTime+=dt;float t=std::clamp((restoreTime-.28f)/.64f,0.f,1.f);
            angle=1.95f*(1.f-t*t*(3-2*t));
            if(restoreTime>=1.2f){restoring=false;down=false;downTime=0;angle=velocity=0;}
            return;
        }
        if(down){angle=std::min(1.95f,angle+dt*4.2f);if(angle>=1.95f)downTime+=dt;if(downTime>=3.f){restoring=true;restoreTime=0;}return;}
        // Friction at the crown and nape gives the worn hood a strong
        // preference for its seated pose. Brief jumps/gusts only flutter.
        float overload=std::max(0.f,wind-8.5f)+((air>.4f)?std::max(0.f,acceleration-19.f)*.22f:0.f);
        slipTime=std::clamp(slipTime+(overload>0?dt*std::min(2.f,overload): -dt*2.5f),0.f,1.f);
        float force=wind*.035f+air*.26f+acceleration*.018f+overload*1.7f;
        velocity+=(force-15.f*angle-6.f*velocity)*dt;
        angle=std::clamp(angle+velocity*dt,0.f,1.95f);
        // Strong gusts or abrupt falls can pull the hood off the head;
        // it remains sewn at the nape rather than becoming a loose item.
        if(slipTime>.72f&&angle>.11f){down=true;downTime=0;velocity=0;slipTime=0;}
    }
    float handWeight()const{
        if(!restoring)return 0;
        float t=std::min(1.f,std::min(restoreTime/.28f,(1.2f-restoreTime)/.28f));
        return std::max(0.f,t*t*(3-2*t));
    }
};
inline Vec hoodFold(Vec bind,float angle){
    float d=std::max(0.f,bind.y-30.f);
    float t=std::clamp(d/2.5f,0.f,1.f);t=t*t*(3-2*t);
    // Rearward arc around the sewn collar; preserve the crown's length.
    float a=angle*t,c=std::cos(a),s=std::sin(a),z=bind.z-1.3f;
    return {bind.x*(1-.20f*t*angle/1.95f),30.f+d*c-z*s,1.3f+d*s+z*c};
}
}
