#pragma once
#include "LowPolyMesh.h"
namespace edw::portrait {
enum Part {Skin,Sclera,Lash,Iris,Brow};
enum Shape {BrowHeight,BrowTilt,LashLength,EyeWidth,EyeHeight,IrisSize,IrisAspect,NoseWidth,NoseLength,NoseTip,
            EarWidth,EarHeight,EarPoint,LipWidth,LipHeight,Smile,JawWidth,ChinLength,ChinWidth,Count};
enum Dye {Brows,Lashes,Whites,Irises,Lips,Ears,Dyes};
struct Style {
    std::array<int,Count> shape{};
    std::array<int,Dyes> color{-1,-1,-1,-1,-1,-1};
    int texture=0;
    bool operator==(const Style&)const=default;
    float amount(int field)const{return shape[field]*.1f;}
};
struct Landmarks {float x,y,rx,ry,mouth,chin,scale,center;};
inline constexpr Landmarks heads[]={
    {1.04f,33.79f,.325f,.41f,32.50f,30.43f,1,0},
    {1.04f,33.79f,.325f,.41f,32.50f,30.43f,1,0},
    {1.16f,33.31f,.435f,.55f,31.88f,29.58f,1.13f,.02f},
    {.98f,33.92f,.315f,.395f,32.69f,30.75f,.95f,0}
};
inline float fall(float d,float r){
    float t=std::max(0.f,1-std::abs(d)/r);
    return t*t*(3-2*t);
}
inline Vec deform(Vec p,size_t id,int part,const Style& s){
    const auto& h=heads[id];
    float x=p.x-h.center,a=std::abs(x),sign=x<0?-1.f:1.f,k=h.scale;
    float dy=(p.y-h.y)/k,dx=(a-h.x)/k;
    auto v=[&](int i){return s.amount(i);};
    if(part==Brow){
        p.y+=k*(.22f*v(BrowHeight)+dx*.27f*v(BrowTilt));
    }else if(part==Lash){
        p.y+=k*v(LashLength)*std::max(0.f,dy-.25f)*.55f;
        p.x+=sign*k*v(LashLength)*std::max(0.f,dx-.35f)*.35f;
    }
    float ear=std::clamp((a/k-1.78f)*2.6f,0.f,1.f)*fall(dy,1.54f)*fall(p.z-.45f,1.38f);
    p.x+=sign*k*ear*(.32f*v(EarWidth)+.44f*v(EarPoint)*std::max(0.f,dy));
    p.y+=k*ear*(dy*.54f*v(EarHeight)+.48f*v(EarPoint)*std::max(0.f,dy));
    if(p.z>-.6f)return p;
    float eye=fall(dx,1.14f)*fall(dy,1.03f);
    p.x+=sign*k*dx*eye*.42f*v(EyeWidth);
    p.y+=k*dy*eye*.49f*v(EyeHeight);
    float nose=fall(a/k,.54f)*fall(dy+.59f,.65f);
    p.x+=x*nose*.8f*v(NoseWidth);
    p.y-=k*nose*.18f*v(NoseLength);
    p.z-=k*nose*.28f*v(NoseTip);
    float lipY=(p.y-h.mouth)/k,lip=fall(a/k,.93f)*fall(lipY,.52f);
    p.x+=x*lip*.58f*v(LipWidth);
    p.y+=k*lip*(lipY*.88f*v(LipHeight)+a/k*.66f*v(Smile));
    float chin=fall((p.y-h.chin)/k,1.9f);
    p.x+=x*(.16f*v(JawWidth)*fall(dy+1.86f,1.18f)+.31f*v(ChinWidth)*chin);
    p.y-=k*.31f*v(ChinLength)*chin;
    return p;
}
// Interpolate these coordinates only on the original eye whites. Depth testing
// and the eye aperture occlude the moving iris without a second raised shell.
inline Vec eyeUV(Vec p,size_t id,const Style& s,Vec gaze){
    auto h=heads[id];
    float size=1+.47f*s.amount(IrisSize),ratio=1+.38f*s.amount(IrisAspect);
    float x=p.x-h.center;
    return {((std::abs(x)-h.x)-(x<0?-1.f:1.f)*gaze.x*13*h.scale)/(h.rx*size*ratio),
            (p.y-h.y-gaze.y*14*h.scale)/(h.ry*size),0};
}
}
