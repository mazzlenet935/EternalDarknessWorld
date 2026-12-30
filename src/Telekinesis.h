#pragma once
#include "Adventure.h"
namespace edw::psi {
inline float length(Vec p){return std::hypot(p.x,p.y,p.z);}
inline Vec diff(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec advance(Vec a,Vec b,float t){return {a.x+t*b.x,a.y+t*b.y,a.z+t*b.z};}
inline float mass(const adventure::Drop& d){
    return std::max(.1f,adventure::physical(d.id).kg*float(d.units));
}
inline bool clear(const voxel::Terrain& t,Vec a,Vec b){
    auto delta=diff(b,a);int n=int(length(delta)*16)+1;
    for(int j=1;j<=n;++j){
        auto p=advance(a,delta,float(j)/n);
        if(t.solidAt(p.x,p.y,p.z))return false;
    }
    return true;
}
inline int pick(const voxel::Terrain& t,const std::vector<adventure::Drop>& drops,Vec origin,Vec dir){
    float best=6.f;int selected=-1;
    for(int i=0;i<int(drops.size());++i){
        auto& d=drops[i];auto p=diff(d.p,origin);float along=p.x*dir.x+p.y*dir.y+p.z*dir.z;
        if(along<=0||along>best||length(diff(p,advance({},dir,along)))>.33f||
           !adventure::classify(d.id).transferable()||!clear(t,origin,d.p))continue;
        selected=i;best=along;
    }
    return selected;
}
inline void pull(adventure::Drop& d,const voxel::Terrain& t,Vec target,float strength,float dt){
    int steps=std::max(1,int(std::ceil(dt*120)));float h=dt/steps;
    Vec velocity{d.vx,d.vy,d.vz};
    for(int j=0;j<steps;++j){
        Vec accel=advance(advance({},diff(target,d.p),85),velocity,-17);
        float cap=std::min(70.f,strength/mass(d));
        velocity=advance(velocity,accel,h*std::min(1.f,cap/std::max(.01f,length(accel))));
        auto next=advance(d.p,velocity,h);
        if(std::abs(next.x)>47.8f||std::abs(next.z)>47.8f||!clear(t,d.p,next)||t.solidAt(next.x,next.y-.09f,next.z)){velocity={};break;}
        d.p=next;
    }
    d.vx=velocity.x;d.vy=velocity.y;d.vz=velocity.z;
}
}
