#pragma once
#include "LowPolyMesh.h"

namespace edw::chibi {
// Chibi is authored in a T pose, with separate child proportions.
// Use the animation's global rotations, rebuilding translations around its own joints.
inline lowpoly::Matrices rig(const lowpoly::Matrices& animation){
    auto out=animation;
    auto attach=[&](int joint,int parent,Vec pivot){
        Vec center=blank::point(out[parent],pivot);
        out[joint].t=blank::sub(center,blank::vector(out[joint],pivot));
    };
    Vec waist{0,15,0};
    out[2].t=blank::sub(blank::add(waist,blank::mul(blank::sub(blank::point(animation[2],{0,20,0}),{0,20,0}),.75f)),blank::vector(out[2],waist));
    attach(33,2,waist);
    attach(4,2,{0,17,0});
    attach(7,4,{0,21.5f,0});
    attach(10,7,{0,22.7f,0});
    for(int s:{1,-1}){
        int leg=s>0?36:39,arm=s>0?15:21;
        attach(leg,33,{s*1.75f,13,0});
        attach(leg+1,leg,{s*1.75f,7,.7f});
        attach(leg+2,leg+1,{s*1.45f,1.3f,.7f});
        for(int i=0;i<3;++i){
            auto& a=out[arm+i];
            Vec x=a.x,y=a.y;
            // Fold each arm down by 78 degrees before applying the authored pose.
            a.x=blank::add(blank::mul(x,.207912f),blank::mul(y,-s*.978148f));
            a.y=blank::add(blank::mul(y,.207912f),blank::mul(x,s*.978148f));
            attach(arm+i,i?arm+i-1:4,{s*(i==0?2.8f:i==1?5.81f:8.86f),20.4f,0});
        }
    }
    return out;
}
inline Vec rest(const lowpoly::Triangle& t,int i){
    return blank::add(blank::bones[t.bone].pivot,blank::mul(t.points[i],16.f));
}
inline Vec tint(const std::array<unsigned char,3>& c,Vec skin){
    if(c[0]==255&&c[1]==255&&c[2]==255)return skin;
    return {c[0]/255.f,c[1]/255.f,c[2]/255.f};
}
}
