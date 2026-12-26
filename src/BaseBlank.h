#pragma once
#include "BaseBlankData.h"
#include <array>
#include <cmath>
#include <cstddef>
namespace edw::blank {
inline constexpr size_t boneCount=sizeof(bones)/sizeof(bones[0]);
inline constexpr size_t cubeCount=sizeof(cubes)/sizeof(cubes[0]);
inline constexpr float modelScale=1.80f/38.2f;
inline Vec add(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec sub(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec mul(Vec a,float s){return {a.x*s,a.y*s,a.z*s};}
inline Vec mix(Vec a,Vec b,float t){return add(a,mul(sub(b,a),t));}
struct BonePose {Vec rotation{},position{},scale{1,1,1};};
using Pose=std::array<BonePose,boneCount>;
inline Vec sampleTrack(const Track& t,float time){
    const Key* k=keys+t.first;
    if(time<=k[0].time)return k[0].value;
    for(int i=1;i<t.count;++i)if(time<=k[i].time){
        float d=k[i].time-k[i-1].time;
        return mix(k[i-1].value,k[i].value,d>0?(time-k[i-1].time)/d:0);
    }
    return k[t.count-1].value;
}
// Limits in the original Bedrock local-axis convention. Apply only to
// sampled humanoid animation, not to authored editor morphs or locators.
inline void constrainHumanPose(Pose& p){
    for(int i:{37,40}){
        auto& r=p[i].rotation;
        r.x=std::clamp(r.x,0.f,145.f);
        r.y=std::clamp(r.y,-8.f,8.f);
        r.z=std::clamp(r.z,-5.f,5.f);
    }
    for(int i:{16,22}){
        auto& r=p[i].rotation;
        r.x=std::clamp(r.x,-150.f,0.f);
        r.y=std::clamp(r.y,-25.f,25.f);
        r.z=std::clamp(r.z,-12.f,12.f);
    }
    for(int i:{38,41}){
        auto& r=p[i].rotation;
        r.x=std::clamp(r.x,-65.f,65.f);
        r.y=std::clamp(r.y,-25.f,25.f);
        r.z=std::clamp(r.z,-25.f,25.f);
    }
    // Preserve original hip/shoulder swing and root motion.
}
inline Pose sampleClip(int id,float phase){
    Pose p{};const Clip& c=clips[id];
    float t=std::clamp(phase,0.f,1.f)*c.length;
    for(int i=0;i<c.count;++i){
        const Track& track=tracks[c.first+i]; auto val=sampleTrack(track,t);auto& b=p[track.bone];
        switch(track.channel){case 0:b.rotation=val;break;case 1:b.position=val;break;case 2:b.scale=val;break;}
    }
    constrainHumanPose(p);
    return p;
}
inline Pose blend(const Pose& a,const Pose& b,float t){
    Pose p{};
    for(size_t i=0;i<boneCount;++i){p[i].rotation=mix(a[i].rotation,b[i].rotation,t);p[i].position=mix(a[i].position,b[i].position,t);p[i].scale=mix(a[i].scale,b[i].scale,t);}
    return p;
}
struct Affine {Vec x{1,0,0},y{0,1,0},z{0,0,1},t{};};
inline Vec vector(const Affine& a,Vec p){return add(add(mul(a.x,p.x),mul(a.y,p.y)),mul(a.z,p.z));}
inline Vec point(const Affine& a,Vec p){return add(vector(a,p),a.t);}
inline Affine compose(const Affine& parent,const Affine& local){
    return {vector(parent,local.x),vector(parent,local.y),vector(parent,local.z),point(parent,local.t)};
}
// Bedrock authored bone angles are clockwise in the model convention.
// Keep every cube and pivot in original coordinates until the final basis conversion.
inline Vec rotate(Vec v,Vec degrees){
    constexpr float k=-3.14159265358979323846f/180.f;
    float x=degrees.x*k,y=degrees.y*k,z=degrees.z*k;
    float cx=std::cos(x),sx=std::sin(x),cy=std::cos(y),sy=std::sin(y),cz=std::cos(z),sz=std::sin(z);
    v={v.x,v.y*cx-v.z*sx,v.y*sx+v.z*cx};
    v={v.x*cy+v.z*sy,v.y,-v.x*sy+v.z*cy};
    return {v.x*cz-v.y*sz,v.x*sz+v.y*cz,v.z};
}
inline std::array<Affine,boneCount> transforms(const Pose& pose){
    std::array<Affine,boneCount> matrices{};
    for(size_t i=0;i<boneCount;++i){
        const auto& b=bones[i];const auto& p=pose[i];Vec r=add(b.rotation,p.rotation);
        Affine a{rotate({p.scale.x,0,0},r),rotate({0,p.scale.y,0},r),rotate({0,0,p.scale.z},r),{}};
        a.t=sub(add(b.pivot,p.position),vector(a,b.pivot));
        matrices[i]=b.parent<0?a:compose(matrices[static_cast<size_t>(b.parent)],a);
    }
    return matrices;
}
using Mesh=std::array<std::array<Vec,8>,cubeCount>;
inline Mesh mesh(const Pose& pose){
    auto m=transforms(pose);Mesh result{};
    for(size_t j=0;j<cubeCount;++j){
        const auto& c=cubes[j];
        for(int i=0;i<8;++i){
            Vec q=point(m[static_cast<size_t>(c.bone)],add(c.origin,{i&1?c.size.x:0,i&2?c.size.y:0,i&4?c.size.z:0}));
            // Source faces -Z, EDW faces +Z. 180-degree Y conversion, feet at y=0.
            result[j][i]={-q.x*modelScale,(q.y+.2f)*modelScale,-q.z*modelScale};
        }
    }
    return result;
}
}
