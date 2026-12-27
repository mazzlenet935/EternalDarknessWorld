#pragma once
#include "Identity.h"
namespace edw::mpm {
// V68 simple wing planes have one incorrect rotation/translation origin.
inline void alignWing(identity::Part& p){
    if(p.name!="ANGEL"&&p.name!="HADA"&&p.name!="SEGADOR"&&p.name!="REPTIL")return;
    std::vector<identity::Triangle> right;
    for(const auto& t:p.triangles)
        if(t.points[0].x+t.points[1].x+t.points[2].x<0)right.push_back(t);
    if(right.empty())return;
    float inner=-100,back=100;
    for(const auto& t:right)for(Vec v:t.points){inner=std::max(inner,v.x);back=std::min(back,v.z);}
    float y0=100,y1=-100;
    for(const auto& t:right)for(Vec v:t.points)
        if(v.x>=inner-.002f&&v.z<=back+.002f){y0=std::min(y0,v.y);y1=std::max(y1,v.y);}
    if(y0>y1)return;
    // Preserve the good half, move its inner edge onto the shoulder blade,
    // then reflect its geometry and colors. IDs and the original bank remain unchanged.
    Vec offset{-.081f-inner,.16f-.5f*(y0+y1),.106f-back};
    for(auto& t:right)for(auto& v:t.points)v=blank::add(v,offset);
    p.triangles=right;
    for(auto t:right){identity::reflect(t);p.triangles.push_back(t);}
    p.alignedWing=true;
}
// Append only after OriginalParts so legacy one-based layer IDs never move.
inline void append(identity::Catalog& bank,const std::filesystem::path& path){
    identity::Reader r(path,"MPM1");
    const auto count=r.count(512);
    if(count!=91)throw std::runtime_error("Incomplete V68 part bank");
    for(unsigned i=0;i<count;++i){
        auto slot=r.get<unsigned char>(),flags=r.get<unsigned char>(),len=r.get<unsigned char>();
        if(slot>=identity::partSlots||flags>3||!len||len>80)throw std::runtime_error("Invalid MPM part");
        auto label=r.bytes(len);
        identity::Part p{std::string(label.begin(),label.end()),{}};
        p.mpm=true;p.replacesLegs=bool(flags&1);p.useSkin=bool(flags&2);
        auto n=r.count(10000);
        if(!n)throw std::runtime_error("Empty MPM mesh");
        p.triangles.reserve(2*n);
        while(n--){
            int b=r.get<unsigned char>();
            if(b>=blank::boneCount)throw std::runtime_error("Invalid MPM joint");
            Vec v[4];
            auto component=[&]{return float(r.get<int16_t>())/8192.f;};
            for(auto& q:v)q={component(),component(),component()};
            auto channel=[&]{return float(r.get<unsigned char>())/255.f;};
            Vec tint{channel(),channel(),channel()};
            p.triangles.push_back({b,{v[0],v[1],v[2]},tint});
            p.triangles.push_back({b,{v[0],v[2],v[3]},tint});
        }
        if(slot==7)alignWing(p);
        bank.parts[slot].push_back(std::move(p));
    }
    if(r.f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected MPM data");
}
inline bool alternative(const identity::Catalog& bank,size_t choice){
    return choice&&choice<=bank.parts[1].size()&&bank.parts[1][choice-1].replacesLegs;
}
}
