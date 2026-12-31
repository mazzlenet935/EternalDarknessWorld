#pragma once
#include "VoxelWorld.h"
#include <sstream>
#include <filesystem>
namespace edw::fixtures {
struct Unit {
    uint64_t id=0;
    int kind=0;
    float x=0,y=0,z=0;
    std::string owner;
    voxel::DynamicBox box()const{return {x,y,z,kind?.65f:2.f,kind?1.9f:.94f,kind?.56f:1.18f,0};}
    bool valid()const{return kind>=0&&kind<3&&std::max(std::abs(x),std::abs(z))<=surfaceworld::Terrain::radius-1.2f&&y>=surfaceworld::Terrain::bottom+3&&y<=320;}
    bool overlaps(const Unit& other)const{
        auto a=box(),b=other.box();
        return std::abs(x-b.x)<(a.w+b.w)*.5f&&std::abs(z-b.z)<(a.d+b.d)*.5f&&y+a.h>b.y&&b.y+b.h>y;
    }
    bool supported(voxel::Terrain& t)const{
        if(!valid())return false;
        auto b=box();
        for(float dx:{-.49f,0.f,.49f})for(float dz:{-.49f,0.f,.49f}){
            float u=x+dx*b.w,v=z+dz*b.d;
            if(std::abs(t.surfaceField.floorBelow(u,y+.4f,v)-y)>.12f||t.staticSolidAt(u,y+.2f,v)||t.staticSolidAt(u,y+b.h,v))return false;
        }
        return true;
    }
};
struct Layout {
    uint64_t next=1;
    std::vector<Unit> items;
    static constexpr size_t limit=64;
    bool space(const Unit& u)const{
        return items.size()<limit&&u.valid()&&std::none_of(items.begin(),items.end(),[&](const Unit& a){return a.overlaps(u);});
    }
    bool add(Unit u){
        if(!space(u)||next>=UINT64_MAX-1)return false;
        u.id=next++;items.push_back(u);return true;
    }
    bool relocate(Unit dest,const std::string& owner,bool admin,float x,float y,float z){
        for(auto& from:items)if(from.id==dest.id){
            if((!admin&&owner!=from.owner)||!dest.valid()||dest.kind!=from.kind||
               std::hypot(from.x-x,from.y-y,from.z-z)>6||std::hypot(dest.x-x,dest.y-y,dest.z-z)>5)return false;
            for(auto& other:items)if(other.id!=from.id&&other.overlaps(dest))return false;
            from.x=dest.x;from.y=dest.y;from.z=dest.z;return true;
        }
        return false;
    }
    bool remove(uint64_t id,const std::string& owner,bool admin,float x,float y,float z){
        for(auto i=items.begin();i!=items.end();++i)if(i->id==id){
            if((!admin&&i->owner!=owner)||std::hypot(i->x-x,i->y-y,i->z-z)>6)return false;
            items.erase(i);return true;
        }
        return false;
    }
    std::string encode(bool disk)const{
        std::ostringstream out;out<<"FIX1 "<<next<<' '<<items.size()<<std::setprecision(9);
        for(auto& a:items){
            out<<'\n'<<a.id<<' '<<a.kind<<' '<<a.x<<' '<<a.y<<' '<<a.z;
            if(disk)out<<' '<<std::quoted(a.owner);
        }
        return out.str();
    }
    bool decode(std::istream& input,bool disk){
        Layout candidate;std::string tag;size_t n;uint64_t last=0;
        if(!(input>>tag>>candidate.next>>n)||tag!="FIX1"||!candidate.next||n>limit)return false;
        for(size_t j=0;j<n;++j){
            Unit a;
            if(!(input>>a.id>>a.kind>>a.x>>a.y>>a.z)||a.id<=last||a.id>=candidate.next||!candidate.space(a))return false;
            if(disk&&(!(input>>std::quoted(a.owner))||a.owner.size()>36))return false;
            last=a.id;candidate.items.push_back(a);
        }
        input>>std::ws;if(!input.eof())return false;
        *this=std::move(candidate);return true;
    }
    bool load(const std::filesystem::path& path){
        if(!std::filesystem::exists(path)){*this={};return true;}
        if(std::filesystem::file_size(path)>16384)return false;
        std::ifstream input(path);return decode(input,true);
    }
    void append(voxel::Terrain& t)const{for(auto& unit:items)t.dynamicBoxes.push_back(unit.box());}
};
}
