#pragma once
#include "VoxelWorld.h"
#include "ItemArchitecture.h"
namespace edw::building {
using voxel::DynamicBox;using surfaceworld::Point;
enum Type {Foundation,Floor,Wall,DoorFrame,WindowFrame,Frame,Roof,Stairs,Count};
struct Recipe{const char* name;int wood,stone,fiber;};
inline constexpr Recipe recipes[]={{"BASE",4,6,2},{"PISO",5,0,1},{"PARED",5,0,2},{"MARCO PUERTA",4,0,2},{"MARCO VENTANA",4,0,2},{"MARCO",3,0,1},{"TECHO",6,0,2},{"ESCALERA",6,0,2}};
inline constexpr int materialIds[]={items::Base+50,items::Base+51,items::Base+52};
inline constexpr size_t maxPlans=256;
struct Plan{
    int type=0,rotation=0;Point p{};std::array<int,3> paid{};
    std::array<int,3> required()const{auto r=recipes[type];return {r.wood,r.stone,r.fiber};}
    bool complete()const{return paid==required();}
    std::vector<DynamicBox> boxes()const{
        std::vector<DynamicBox> out;auto add=[&](float x,float y,float z,float w,float h,float d){
            for(int i=0;i<rotation;++i){float a=x;x=z;z=-a;std::swap(w,d);}
            out.push_back({p.x+x,p.y+y,p.z+z,w,h,d,0});
        };
        auto beam=[&](float x,float y,float h){add(x,y,0,.16f,h,.18f);};
        switch(type){
            case Foundation:add(0,0,0,2,.35f,2);break;
            case Floor:case Roof:add(0,0,0,2,.16f,2);break;
            case Wall:add(0,0,0,2,2,.16f);break;
            case DoorFrame:beam(-.81f,0,2);beam(.81f,0,2);add(0,1.78f,0,1.46f,.22f,.18f);break;
            case WindowFrame:add(0,0,0,2,.8f,.16f);add(0,1.65f,0,2,.35f,.16f);add(-.83f,.8f,0,.34f,.85f,.16f);add(.83f,.8f,0,.34f,.85f,.16f);break;
            case Frame:beam(-.84f,0,2);beam(.84f,0,2);add(0,1.82f,0,1.52f,.18f,.18f);break;
            case Stairs:for(int i=0;i<10;++i)add(0,0,-.9f+i*.2f,2,.2f*(i+1),.2f);break;
        }
        return out;
    }
    bool fund(items::Inventory& inv,bool creative){
        auto req=required();for(int i=0;i<3;++i)if(paid[i]<req[i]&&(creative||inv.take(materialIds[i]))){++paid[i];return true;}return false;
    }
};
inline bool overlap(const DynamicBox& a,const DynamicBox& b){return std::abs(a.x-b.x)<(a.w+b.w)*.5f-.025f&&std::abs(a.z-b.z)<(a.d+b.d)*.5f-.025f&&a.y<b.y+b.h-.025f&&b.y<a.y+a.h-.025f;}
inline float distance(Point a,Point b){return surfaceworld::length(a-b);}
inline float rayBox(Point o,Point d,const DynamicBox& b,float range,float pad=0){
    float lo=0,hi=range;
    float p[]={o.x,o.y,o.z},v[]={d.x,d.y,d.z},mn[]={b.x-b.w*.5f-pad,b.y-pad,b.z-b.d*.5f-pad},mx[]={b.x+b.w*.5f+pad,b.y+b.h+pad,b.z+b.d*.5f+pad};
    for(int i=0;i<3;++i){if(std::abs(v[i])<1e-5f){if(p[i]<mn[i]||p[i]>mx[i])return -1;continue;}float a=(mn[i]-p[i])/v[i],z=(mx[i]-p[i])/v[i];if(a>z)std::swap(a,z);lo=std::max(lo,a);hi=std::min(hi,z);if(lo>hi)return -1;}
    return lo;
}
struct Site{
    std::vector<Plan> plans;bool starter=false;
    void sync(voxel::Terrain& t)const{t.dynamicBoxes.clear();for(auto& p:plans)if(p.complete())for(auto b:p.boxes())t.dynamicBoxes.push_back(b);}
    bool valid(const Plan& p,const voxel::Terrain& t,Point player,float h)const{
        if(p.type<0||p.type>=Count||p.rotation<0||p.rotation>3||p.p.y<voxel::Bottom||p.p.y>40||plans.size()>=maxPlans)return false;
        bool supported=false;
        for(auto b:p.boxes()){
            if(b.x-b.w*.5f<voxel::Min||b.x+b.w*.5f>=voxel::Max||b.z-b.d*.5f<voxel::Min||b.z+b.d*.5f>=voxel::Max)return false;
            if(voxel::intersects(b,player.x,player.y,player.z,.32f,h))return false;
            for(auto& m:t.mobs)if(m.hp>0&&voxel::intersects(b,m.x,m.y,m.z,.30f,1.8f))return false;
            for(auto& other:plans)for(auto a:other.boxes())if(overlap(a,b))return false;
            if(t.surfaceField.solid({b.x,b.y+.05f,b.z}))return false;
            if(t.surfaceField.solid({b.x,b.y-.12f,b.z}))supported=true;
            for(auto a:t.dynamicBoxes)if(std::abs(b.y-(a.y+a.h))<.06f&&std::abs(a.x-b.x)<(a.w+b.w)*.5f&&std::abs(a.z-b.z)<(a.d+b.d)*.5f)supported=true;
        }
        return supported;
    }
    int target(Point o,Point d,float limit)const{
        int best=-1;float nearestDistance=limit;
        for(size_t i=0;i<plans.size();++i)for(auto b:plans[i].boxes()){float s=rayBox(o,d,b,nearestDistance,.12f);if(s>=0&&s<nearestDistance){nearestDistance=s;best=int(i);}}return best;
    }
    bool save(std::ostream& o)const{o<<"EDW_BLUEPRINTS_1 "<<starter<<' '<<plans.size()<<'\n';for(auto& p:plans)o<<p.type<<' '<<p.rotation<<' '<<p.p.x<<' '<<p.p.y<<' '<<p.p.z<<' '<<p.paid[0]<<' '<<p.paid[1]<<' '<<p.paid[2]<<'\n';return bool(o);}
    bool load(std::istream& in){Site s;std::string tag;size_t n;if(!(in>>tag>>s.starter>>n)||tag!="EDW_BLUEPRINTS_1"||n>maxPlans)return false;for(size_t i=0;i<n;++i){Plan p;if(!(in>>p.type>>p.rotation>>p.p.x>>p.p.y>>p.p.z>>p.paid[0]>>p.paid[1]>>p.paid[2])||p.type<0||p.type>=Count||p.rotation<0||p.rotation>3||!std::isfinite(p.p.x)||!std::isfinite(p.p.y)||!std::isfinite(p.p.z)||!surfaceworld::Terrain::inBounds(p.p)||p.p.y<voxel::Bottom||p.p.y>40)return false;auto req=p.required();for(int j=0;j<3;++j)if(p.paid[j]<0||p.paid[j]>req[j])return false;s.plans.push_back(p);}*this=std::move(s);return true;}
};
}
