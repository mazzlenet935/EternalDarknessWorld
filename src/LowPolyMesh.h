#pragma once
#include "BaseBlank.h"
#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <array>
#include <map>
#include <tuple>

namespace edw::lowpoly {
inline constexpr const char* bodyFiles[]={"male","female","female16","female35"};
inline constexpr const char* bodyLabels[]={"MASCULINO BASE","FEMENINO BASE"};
inline constexpr size_t bodyCount=std::size(bodyFiles),familyCount=std::size(bodyLabels);
inline constexpr size_t age25=1,age16=2,age35=3;
inline bool femaleBody(size_t index){return index>=age25&&index<bodyCount;}
struct FaceUV {uint16_t u{},v{};};
struct Triangle {int bone; uint32_t region; std::array<Vec,3> points; std::array<Vec,3> normals; float shade=1.f; std::array<unsigned char,3> joints{}; std::array<std::array<unsigned char,3>,3> tint{}; std::array<FaceUV,3> uv{}; unsigned char feature=0; std::array<std::array<signed char,3>,3> ear{};};
inline int vertexBone(int owner,unsigned char joint){return joint?int(joint):owner;}
inline Vec rebase(Vec p,int from,int to){
    if(from==to)return p;
    return blank::add(p,blank::mul(blank::sub(blank::bones[from].pivot,blank::bones[to].pivot),1.f/16));
}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec unit(Vec v){float n=std::sqrt(dot(v,v));return n>1e-8f?blank::mul(v,1/n):Vec{0,1,0};}
using Mesh=std::vector<Triangle>;
inline uint32_t readU32(std::istream& f){
    unsigned char b[4];if(!f.read(reinterpret_cast<char*>(b),4))throw std::runtime_error("Truncated ECC mesh");
    return (uint32_t(b[0])<<24)|(uint32_t(b[1])<<16)|(uint32_t(b[2])<<8)|uint32_t(b[3]);
}
inline float readF32(std::istream& f){
    float v=std::bit_cast<float>(readU32(f));if(!std::isfinite(v)||std::abs(v)>10.f)throw std::runtime_error("Invalid ECC vertex");return v;
}
// Indexed, pre-bound GLB. Keep shared vertices across bone boundaries so
// faces on both sides of a joint use identical skinning and normals.
inline Mesh loadHumanoid(std::istream& in){
    auto count=readU32(in),faces=readU32(in);
    if((count!=6421||faces!=10680)&&(count!=5781||faces!=11500)&&(count!=8648||faces!=16942))throw std::runtime_error("Invalid humanoid header");
    struct Vertex{Vec p{},normal{};unsigned char joint{};std::array<unsigned char,3> tint{};};
    std::vector<Vertex> vertices(count);
    auto byte=[&](){int n=in.get();if(n<0)throw std::runtime_error("Truncated humanoid");return n;};
    auto word=[&](){int hi=byte();return hi*256+byte();};
    auto coord=[&](){int v=word();return (v>=32768?v-65536:v)/800.f;};
    for(auto& v:vertices){
        v.p={coord(),coord(),coord()};
        int bone=byte();
        if(!bone||size_t(bone)>=blank::boneCount)throw std::runtime_error("Invalid humanoid bone");
        v.joint=static_cast<unsigned char>(bone);
        for(auto& channel:v.tint)channel=static_cast<unsigned char>(byte());
    }
    // Both GLB primitives duplicate the neck loop. Use a single weight
    // at every shared position, including the UV seam behind the head.
    using Position=std::tuple<float,float,float>;
    auto key=[](Vec p){return Position{p.x,p.y,p.z};};
    std::map<Position,unsigned> rings;
    for(auto& v:vertices)if(v.p.y>28&&v.p.y<32)
        rings[key(v.p)]|=v.joint==10?1u:2u;
    for(auto& v:vertices)if(v.p.y>28&&v.p.y<32&&rings.at(key(v.p))==3)v.joint=7;
    std::vector<std::array<int,3>> indices(faces);
    Mesh mesh(faces);
    for(size_t k=0;k<faces;++k){
        auto& ids=indices[k];auto& t=mesh[k];
        for(auto& id:ids){
            id=word();if(size_t(id)>=vertices.size())throw std::runtime_error("Invalid humanoid index");
        }
        t.region=byte();if(t.region<1||t.region>3)throw std::runtime_error("Invalid humanoid material");
        auto& a=vertices[ids[0]];auto& b=vertices[ids[1]];auto& c=vertices[ids[2]];
        t.bone=b.joint==c.joint?b.joint:a.joint;
        Vec n=cross(blank::sub(b.p,a.p),blank::sub(c.p,a.p));
        for(auto id:ids)vertices[id].normal=blank::add(vertices[id].normal,n);
    }
    if(in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected humanoid data");
    std::map<Position,Vec> smooth;
    for(auto& v:vertices)if(v.p.y>28&&v.p.y<32){
        auto& n=smooth[key(v.p)];n=blank::add(n,v.normal);
    }
    for(auto& v:vertices)if(v.p.y>28&&v.p.y<32)v.normal=smooth.at(key(v.p));
    for(size_t k=0;k<faces;++k){
        auto& t=mesh[k];
        for(int i=0;i<3;++i){
            auto& v=vertices[indices[k][i]];
            t.points[i]=blank::mul(blank::sub(v.p,blank::bones[t.bone].pivot),1.f/16);
            t.joints[i]=v.joint;t.tint[i]=v.tint;
            t.normals[i]=unit(v.normal);
        }
    }
    return mesh;
}
inline Mesh load(const std::filesystem::path& file){
    std::ifstream f(file,std::ios::binary);
    if(!f)throw std::runtime_error("Missing mesh: "+file.string());
    auto magic=readU32(f);
    if(magic==0x41473031u)return loadHumanoid(f);
    if(magic!=0x45434314u)throw std::runtime_error("Unsupported ECC mesh format");
    auto groups=readU32(f);if(groups>128)throw std::runtime_error("Too many ECC groups");
    Mesh result;
    using Key=std::tuple<int,int,int,int>;
    auto key=[](int bone,Vec p){return Key{bone,int(std::lround(p.x*100000)),int(std::lround(p.y*100000)),int(std::lround(p.z*100000))};};
    std::map<Key,Vec> normals;
    for(uint32_t group=0;group<groups;++group){
        auto bone=readU32(f),count=readU32(f);if(bone>=blank::boneCount||count>100000||result.size()+count>100000)throw std::runtime_error("Invalid ECC group");
        for(uint32_t i=0;i<count;++i){
            Triangle t{};t.bone=int(bone);t.region=readU32(f);
            for(Vec& p:t.points)p={readF32(f),readF32(f),readF32(f)};
            Vec n=cross(blank::sub(t.points[1],t.points[0]),blank::sub(t.points[2],t.points[0]));
            for(Vec p:t.points){auto& dst=normals[key(t.bone,p)];dst=blank::add(dst,n);}
            result.push_back(t);
        }
    }
    if(f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected ECC mesh data");
    for(auto& t:result)for(size_t i=0;i<3;++i)t.normals[i]=unit(normals[key(t.bone,t.points[i])]);
    return result;
}
using Matrices=std::array<blank::Affine,blank::boneCount>;
inline Vec modelPoint(Vec q){return {-q.x*blank::modelScale,(q.y+.2f)*blank::modelScale,-q.z*blank::modelScale};}
inline Vec point(const Matrices& matrices,int bone,Vec local){
    // ECC vertices use 1/16 of the rig's authored coordinates and are bone-local.
    Vec q=blank::point(matrices[bone],blank::add(blank::bones[bone].pivot,blank::mul(local,16.f)));
    return lowpoly::modelPoint(q);
}
inline Vec normal(const Matrices& matrices,int bone,Vec n){
    Vec q=blank::vector(matrices[bone],n);return unit({-q.x,q.y,-q.z});
}
inline float footHeight(const Mesh& mesh,const Matrices& matrices){
    float low=100.f;
    for(auto& t:mesh)if(t.bone==38||t.bone==41)for(Vec p:t.points)low=std::min(low,point(matrices,t.bone,p).y);
    return low<99?low:0.f;
}
}
