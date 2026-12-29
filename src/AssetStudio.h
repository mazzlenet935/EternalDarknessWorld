#pragma once
#include "AnimationStudio.h"

namespace edw::eal {
template<class T> struct History {
    std::vector<T> past,future;
    void record(T value){
        if(past.size()>=48)past.erase(past.begin());
        past.push_back(std::move(value));future.clear();
    }
    bool step(bool redo,T& current){
        auto& source=redo?future:past;
        auto& dest=redo?past:future;
        if(source.empty())return false;
        dest.push_back(std::move(current));
        current=std::move(source.back());source.pop_back();return true;
    }
};
inline bool active=false;
inline bool studio(){return active||eas::state.active;}
inline constexpr const char* titles[]={"VISTA 3D","BIBLIOTECA","","JERARQUIA","OPCIONES"};
inline dock::Layout defaults(){
    auto l=eas::defaults();
    l.panels[dock::Parts]={8,519,1350,219};
    l.panels[dock::Library].h=l.panels[dock::Inspector].h=466;
    return l;
}
inline dock::Box canvas(int id){
    if(id==dock::Viewport||id==dock::Library)return eas::canvas(id);
    auto r=defaults().panels[id];
    return {0,-25,r.w,r.h-1};
}
inline bool capturing=false,rigged=true;
inline bool editing(){return eas::state.active||(active&&rigged&&!capturing);}
inline size_t layerStart=0;
inline void applyPose(const eas::Draft& rig,blank::Pose& pose){
    for(int b=0;b<eas::base;++b)pose[b]=rig.value(b,0,pose[b]);
}
inline int selected=-1,hot=-1;
inline int card(float x,float y){
    x-=10;y-=47;
    if(x<0||y<0||x>=1335||y>=140||std::fmod(x,267.f)>=261||std::fmod(y,70.f)>=64)return -1;
    return int(y/70)*5+int(x/267);
}
// Intersect a camera-facing plane at the depth of the model.
inline Vec drop(Vec eye,Vec ray,Vec forward,Vec center){
    float depth=lowpoly::dot(blank::sub(center,eye),forward);
    return blank::add(eye,blank::mul(ray,(depth>.05f?depth:2.f)/std::max(.001f,lowpoly::dot(ray,forward))));
}
}
