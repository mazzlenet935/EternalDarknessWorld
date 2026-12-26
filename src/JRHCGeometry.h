#pragma once
#include "LowPolyMesh.h"
#include <array>
#include <cmath>
namespace edw::jrhc {
// Geometry primitive matching HairModel.createBodyLayer. Transforms are
// supplied by the preset adapter; no assumptions about encoded field order.
struct Segment {Vec offset{};Vec radians{};float width=1.f;};
inline Vec rotateSegment(Vec p,Vec r){
    float c=std::cos(r.x),s=std::sin(r.x);
    p={p.x,c*p.y-s*p.z,s*p.y+c*p.z};
    c=std::cos(r.y);s=std::sin(r.y);
    p={c*p.x+s*p.z,p.y,-s*p.x+c*p.z};
    c=std::cos(r.z);s=std::sin(r.z);
    return {c*p.x-s*p.y,s*p.x+c*p.y,p.z};
}
inline Vec applySegment(Vec p,const Segment& t){
    Vec q=blank::add(t.offset,rotateSegment(p,t.radians));
    return {q.x*1.01f*t.width,q.y,q.z*1.01f*t.width};
}
inline void appendStrand(lowpoly::Mesh& mesh,const std::array<Segment,4>& chain,std::size_t count){
    constexpr int faces[6][4]={{0,3,2,1},{4,5,6,7},{0,1,5,4},{3,7,6,2},{0,4,7,3},{1,2,6,5}};
    for(std::size_t i=0;i<std::min(count,chain.size());++i){
        float y=i==0?-1.f:0.f;
        std::array<Vec,8> p={Vec{-1,y,-1},Vec{1,y,-1},Vec{1,y+3,-1},Vec{-1,y+3,-1},Vec{-1,y,1},Vec{1,y,1},Vec{1,y+3,1},Vec{-1,y+3,1}};
        for(auto& v:p){
            for(std::size_t j=i+1;j>0;--j)v=applySegment(v,chain[j-1]);
            // Minecraft model coordinates are Y-down; ECC is Y-up.
            v={v.x*.044f,.0125f-v.y*.048f,v.z*.046f-.0375f};
        }
        auto tri=[&](int a,int b,int c){
            Vec n=lowpoly::unit(lowpoly::cross(blank::sub(p[c],p[a]),blank::sub(p[b],p[a])));
            mesh.push_back({10,0,{p[a],p[c],p[b]},{n,n,n}});
        };
        for(auto& f:faces){tri(f[0],f[1],f[2]);tri(f[0],f[2],f[3]);}
    }
}
}
