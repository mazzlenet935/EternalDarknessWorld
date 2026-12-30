#pragma once
#include "World.h"
namespace edw::spatial {
// Coordinates on the panel are [-1,1]. Use one basis for rendering and picking.
struct Frame {
    Vec eye,forward,side,up,panelUp,right,normal,center;
    float half=1,tanY=1,aspect=1;
    static constexpr float ratio=941.f/1672;
    static Vec add(Vec a,Vec b,float f){return {a.x+f*b.x,a.y+f*b.y,a.z+f*b.z};}
    static float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
    static Vec norm(Vec a){return add({},a,1/std::max(.000001f,std::sqrt(dot(a,a))));}
    void setup(Vec origin,Vec target,float ar,float tangent,bool first,float mx=.21f,float my=0){
        eye=origin;aspect=ar;tanY=tangent;
        auto axis=add(target,eye,-1);
        forward=norm(axis);side=norm({forward.z,0,-forward.x});
        up={side.z*forward.y,side.x*forward.z-side.z*forward.x,-side.x*forward.y};
        // Tilt towards the pointer, keeping the ray in the original camera basis.
        float tx=-.018f-.045f*std::clamp((mx-.21f)/.65f,-1.f,1.f);
        float ty=-.045f*std::clamp(my/.65f,-1.f,1.f);
        right=norm(add(side,forward,tx));
        normal=norm(add(add(forward,side,-tx),up,-ty));
        panelUp=norm(add(add(up,forward,ty),right,-ty*dot(forward,right)));
        float depth=first?1.05f:std::sqrt(dot(axis,axis))+.85f;
        center=add(add(eye,forward,depth),side,.21f*depth*tanY*aspect);
        half=depth*tanY*std::min(.655f*aspect,.655f/ratio);
    }
    Vec point(float x,float y)const{return add(add(center,right,x*half),panelUp,y*half*ratio);}
    std::pair<float,float> local(float x,float y)const{
        auto ray=add(add(forward,side,x*tanY*aspect),up,y*tanY);
        float den=dot(ray,normal);
        if(den<.00001f)return {-3,-3};
        auto offset=add(center,eye,-1);
        auto p=add(add({},ray,dot(offset,normal)/den),offset,-1);
        return {dot(p,right)/half,dot(p,panelUp)/(half*ratio)};
    }
};
}
