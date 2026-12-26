#pragma once
#include "Appearance.h"

namespace edw::secondary {
// V68 Default Girl main.animation.json: Hair_Physics and parallel0.
// Filter in seconds and degrees. Semi-implicit steps keep the response
// bounded when rendering more slowly than the simulation.
struct Spring {
    float position{},velocity{},previous{};
    float follow(float target,float hz,float damping,float response,float dt){
        constexpr float tau=6.283185307f;
        const float w=tau*hz;
        int count=std::max(1,int(std::ceil(dt*240)));
        float h=dt/count,rate=(target-previous)/dt;
        for(int i=1;i<=count;++i){
            float input=previous+rate*h*i+response*damping*rate/w;
            velocity+=(w*w*(input-position)-2*damping*w*velocity)*h;
            position+=velocity*h;
        }
        previous=target;
        return position;
    }
};
struct Frame {
    Vec torso;
    float yaw,pitch,headYaw;
    size_t body,clip;
    bool preview;
};
inline Frame capture(const lowpoly::Matrices& m,const appearance::Appearance& look,Vec origin,float yaw,float floor,size_t clip,bool preview){
    auto q=appearance::point(m,4,{0,.125f,0},look);
    float c=std::cos(yaw),s=std::sin(yaw);
    auto dir=lowpoly::unit(m[10].z);
    return {blank::add(origin,{c*q.x+s*q.z,q.y+floor,c*q.z-s*q.x}),yaw,
            std::asin(std::clamp(dir.y,-1.f,1.f))*57.29578f,std::atan2(dir.x,dir.z),look.body,clip,preview};
}
struct Rig {
    Spring lift,speed,turn,tilt,chestY,chestRun,chestTurn;
    std::array<Spring,3> lagX{},lagZ{};
    // Cumulative integral of segment directions, sampled once per frame.
    std::array<Vec,5> curve{};
    blank::Affine breast{};
    Frame last{};
    float time=-1,flex=0,twist=0;
    void update(Frame frame,float now){
        float dt=now-time;
        Vec delta=blank::sub(frame.torso,last.torso);
        bool changed=frame.body!=last.body||frame.clip!=last.clip||frame.preview!=last.preview;
        if(time<0||dt<0||dt>.25f||changed||lowpoly::dot(delta,delta)>2.25f){
            *this=Rig{};time=now;last=frame;return;
        }
        if(dt<.00001f)return;
        float vy=std::clamp(delta.y/dt,-30.f,30.f);
        float ground=std::min(20.f,std::hypot(delta.x,delta.z)/dt);
        float yawRate=std::remainder(frame.yaw-last.yaw,6.283185307f)*57.29578f/dt;
        float headRate=yawRate+std::remainder(frame.headYaw-last.headYaw,6.283185307f)*57.29578f/dt;
        time=now;last=frame;
        float vertical=chestY.follow(vy,3,.3f,0,dt);
        float horizontal=chestRun.follow(ground,2,.5f,1,dt);
        flex=std::clamp(vertical+horizontal,-10.f,10.f);
        twist=std::clamp(chestTurn.follow(std::clamp(-.01f*yawRate,-30.f,30.f),3,.3f,0,dt),-7.f,7.f);
        Vec angles{flex,twist,0};
        breast.x=blank::rotate({1-.002f*flex,0,0},angles);
        breast.y=blank::rotate({0,1+.01f*flex,0},angles);
        breast.z=blank::rotate({0,0,1-.008f*flex},angles);
        float z=turn.follow(std::clamp(.05f*headRate,-60.f,60.f),1.2f,.4f,0,dt);
        float x=lift.follow(std::clamp(-5*vy,-10.f,150.f),1.5f,.6f,0,dt)
            +speed.follow(ground,1.5f,.6f,0,dt)+.6f*std::abs(z)
            +tilt.follow(std::clamp(frame.pitch,-10.f,32.f),1,.6f,0,dt);
        for(size_t i=0;i<4;++i){
            if(i){
                x=lagX[i-1].follow(x,2,.5f,.2f,dt);
                z=lagZ[i-1].follow(z,2,.5f,.2f,dt);
            }
            // Keep the hanging chain behind the neck even on jump takeoff.
            float a=std::clamp(x,-3.f,46.f)*.017453293f;
            float b=std::clamp(z,-28.f,28.f)*.017453293f;
            Vec direction{std::sin(b)*std::cos(a),1-std::cos(a)*std::cos(b),std::sin(a)};
            curve[i+1]=blank::add(curve[i],blank::mul(direction,.27f));
        }
    }
    Vec hair(Vec p)const{
        if(p.y>=.31f)return p;
        float d=std::min(4.f,(.31f-p.y)/.27f);
        unsigned i=std::min(3u,unsigned(d));
        Vec shift=blank::mix(curve[i],curve[i+1],d-i);
        float w=std::min(1.f,d*.75f);
        // Fringe stays close to the face. Side locks move less than rear locks.
        float back=std::clamp((p.z+.18f)*3.4f,0.f,1.f);
        shift.z*=back;shift.x*=.35f+.65f*back;
        shift.y*=.25f+.75f*back;
        return blank::add(p,blank::mul(shift,w));
    }
    Vec chest(Vec p,int size,bool female)const{
        if(p.z>=0||(!female&&!size))return p;
        float w=appearance::region(p.y,.065f,.165f)*appearance::region(std::abs(p.x),.1f,.17f);
        if(w==0)return p;
        p.z-=w*.025f*size;
        // Same bind-space coordinates for skin, fitted clothing and catalog tops.
        // Breast pivot relative to the Base Blank UpperBody pivot, in ECC units.
        constexpr Vec pivot{0,.16f,-.124f};
        auto offset=blank::sub(p,pivot);
        auto moved=blank::vector(breast,offset);
        return blank::add(p,blank::mul(blank::sub(moved,offset),w*std::min(1.f,-p.z*14.f)));
    }
};
}
