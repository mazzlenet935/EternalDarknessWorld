#pragma once
#include "BaseBlank.h"
#include <algorithm>
#include <cmath>
namespace edw::eas {
struct Camera {
    Vec eye{},center{},joint{};
    bool bones=false;
    std::array<Vec,blank::boneCount> joints{};
    float yaw=0,pitch=0,radius=2;
    bool orbit=false,grid=true,keyboard=true,selected=false;
    static constexpr float pi=3.14159265f;
    Vec forward()const{
        return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
    }
    Vec right()const{return {std::cos(yaw),0,-std::sin(yaw)};}
    void place(){eye=blank::sub(center,blank::mul(forward(),radius));}
    void frame(float stature,int view=-1){
        center={0,.92f*stature,0};
        yaw=pi+(view<0?0:view*pi*.5f);pitch=view<0?-.23f:0.f;
        radius=2.14f*stature;orbit=false;keyboard=true;place();
    }
    void focus(float stature){
        keyboard=true;
        if(orbit){orbit=false;return;}
        center=selected?joint:Vec{0,.92f*stature,0};
        Vec d=blank::sub(center,eye);
        float len=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
        radius=std::clamp(len,.15f,500.f);
        if(len>.0001f){
            yaw=std::atan2(d.x,d.z);
            pitch=std::clamp(std::asin(std::clamp(d.y/len,-1.f,1.f)),-1.45f,1.45f);
        }
        orbit=true;place();
    }
    void rotate(float dx,float dy){
        yaw+=dx*.004f;pitch=std::clamp(pitch-dy*.004f,-1.45f,1.45f);
        if(orbit)place();
    }
    void wheel(float steps){
        if(orbit){radius=std::clamp(radius-.5f*steps,.15f,500.f);place();}
        else eye=blank::add(eye,blank::mul({std::sin(yaw),std::sin(pitch),std::cos(yaw)},steps));
    }
    void move(float dt,float ahead,float side,float up,bool fast){
        if(!keyboard)return;
        if(orbit){
            float amount=dt*(fast?3.f:1.2f);
            yaw-=side*amount;pitch=std::clamp(pitch-up*amount,-1.45f,1.45f);
            radius=std::clamp(radius-2*amount*ahead,.15f,500.f);place();
        }else{
            Vec delta=blank::add(blank::mul(forward(),ahead),blank::mul(right(),side));
            delta.y+=up;eye=blank::add(eye,blank::mul(delta,dt*(fast?18.f:6.f)));
        }
    }
};
inline Camera camera;
}
