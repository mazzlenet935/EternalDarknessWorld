#pragma once
#include "LowPolyMesh.h"
#include <random>
#include <istream>
#include <ostream>

namespace edw::particles {
enum Field { Radius,Rate,Speed,Spread,Lifetime,Gravity,Size,Tint,Fields };
inline constexpr const char* names[]={"RADIO CM","POR SEGUNDO","VEL M/S","CONO GRADOS","VIDA SEG","GRAVEDAD","TAMANO CM","COLOR"};
inline constexpr const char* colors[]={"CHI","FUEGO","HIELO","ORO","SOMBRA","CURA","ROJO","BLANCO"};
inline constexpr Vec palette[]={{.18f,1,.85f},{1,.36f,.06f},{.25f,.65f,1},{1,.82f,.17f},{.7f,.23f,1},{.43f,1,.25f},{1,.14f,.2f},{1,1,1}};
inline constexpr int minimum[]={1,1,1,0,1,-20,1,0},maximum[]={50,120,100,85,60,20,20,7};
struct Config {
    // Integer tenths for lifetime and speed. The disk lies in local XY and faces -Z.
    std::array<int,Fields> value{7,24,12,12,12,0,3,0};
    bool enabled=true;
    void adjust(int i,int dir){
        int step=i==Rate?4:i==Spread?5:1;
        value[i]=std::clamp(value[i]+dir*step,minimum[i],maximum[i]);
    }
    bool save(std::ostream& out)const{
        out<<"EDW_EMITTER_1";
        for(int n:value)out<<' '<<n;
        return bool(out<<' '<<int(enabled)<<'\n');
    }
    bool load(std::istream& in){
        Config next;std::string tag,tail;
        if(!(in>>tag)||tag!="EDW_EMITTER_1")return false;
        for(int i=0;i<Fields;++i)if(!(in>>next.value[i])||next.value[i]<minimum[i]||next.value[i]>maximum[i])return false;
        int active;
        if(!(in>>active)||(active!=0&&active!=1)||(in>>tail))return false;
        next.enabled=active!=0;*this=next;return true;
    }
};
inline Vec normal(const blank::Affine& frame){
    auto n=lowpoly::cross(frame.y,frame.x);
    return lowpoly::dot(n,n)>1.e-16f?lowpoly::unit(n):Vec{};
}
inline bool visible(const blank::Affine& frame,Vec eye){
    return lowpoly::dot(normal(frame),blank::sub(eye,frame.t))>0;
}
struct Spark {Vec p,v;float age;};
struct Emitter {
    std::vector<Spark> live;
    std::minstd_rand random{123};
    float fraction=0,last=-1;
    float sample(){return std::generate_canonical<float,24>(random);}
    void tick(const Config& config,const blank::Affine& frame,float now,size_t& available){
        auto& c=config.value;
        float dt=last<0?0:std::clamp(now-last,0.f,.1f);
        last=now;
        if(!config.enabled){live.clear();fraction=0;return;}
        for(auto& p:live){
            p.age+=dt;p.p=blank::add(p.p,blank::mul(p.v,dt));
            p.p.y-=.5f*c[Gravity]*dt*dt;p.v.y-=c[Gravity]*dt;
        }
        std::erase_if(live,[&](auto& p){return p.age>=c[Lifetime]*.1f;});
        if(live.size()>available)live.resize(available);
        available-=live.size();
        fraction+=dt*c[Rate];int count=int(fraction);fraction-=count;
        if(!count||!available)return;
        Vec n=normal(frame);
        if(lowpoly::dot(n,n)<.5f)return;
        Vec x=lowpoly::unit(frame.x),y=lowpoly::cross(x,n);
        for(int i=0;i<count&&available&&live.size()<512;++i){
            float r=.01f*c[Radius]*std::sqrt(sample()),a=6.2831853f*sample();
            Vec origin=blank::point(frame,{r*std::cos(a),r*std::sin(a),0});
            float z=1-sample()*(1-std::cos(c[Spread]*.017453293f)),b=6.2831853f*sample();
            Vec tangent=blank::add(blank::mul(x,std::cos(b)),blank::mul(y,std::sin(b)));
            Vec dir=blank::add(blank::mul(n,z),blank::mul(tangent,std::sqrt(std::max(0.f,1-z*z))));
            live.push_back({origin,blank::mul(dir,c[Speed]*.1f),0});--available;
        }
    }
};
}
