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

namespace edw::eal {
struct Placement {
    // -1 is the scene, -2-b is body joint b, nonnegative values index scene objects.
    int parent=-1;
    blank::Affine local{};
};
inline std::array<blank::Affine,eas::base> sockets{};
template<class List> bool accepts(const List& objects,int child,int parent){
    for(int n=0;parent>=0;++n){
        if(parent==child||parent>=int(objects.size())||n>=int(objects.size()))return false;
        parent=objects[parent].pose.parent;
    }
    return parent>=-1-eas::base;
}
template<class List> blank::Affine parentFrame(const List& objects,int parent){
    blank::Affine result{};
    while(parent>=0){
        auto& p=objects[parent].pose;
        result=blank::compose(p.local,result);parent=p.parent;
    }
    if(parent<-1&&rigged)result=blank::compose(sockets[-2-parent],result);
    return result;
}
inline bool clipLine(Vec& a,Vec& b,float left,float top,float right,float bottom){
    float lo=0,hi=1;
    auto edge=[&](float p,float q){
        if(std::abs(p)<1e-7f)return q>=0;
        if(p<0)lo=std::max(lo,q/p);else hi=std::min(hi,q/p);
        return lo<=hi;
    };
    auto d=blank::sub(b,a);
    if(!edge(-d.x,a.x-left)||!edge(d.x,right-a.x)||!edge(-d.y,a.y-top)||!edge(d.y,bottom-a.y))return false;
    b=blank::add(a,blank::mul(d,hi));a=blank::add(a,blank::mul(d,lo));return true;
}
inline std::array<Vec,eas::bones> lineA{},lineB{};
inline std::array<bool,eas::bones> visible{};
}
