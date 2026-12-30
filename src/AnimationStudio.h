#pragma once
#include "ECCLayout.h"
#include "EASEditor.h"

namespace edw::eas {
inline dock::Layout defaults(){
    dock::Layout l;
    l.panels={{{282,46,756,466},{282,519,756,219},{8,500,266,230,true},
               {8,46,266,692},{1046,46,312,692}}};
    return l;
}
inline constexpr const char* titles[]={"VISTA 3D","LINEA DE TIEMPO","","JERARQUIA","AJUSTES"};
inline dock::Box canvas(int id){
    if(id==dock::Viewport)return dock::source[id];
    return {0,-25,id==dock::Parts?756.f:id==dock::Library?266.f:312.f,id==dock::Parts?218.f:691.f};
}
struct Studio {
    bool active=false,playing=false,loop=true,scrubbing=false;
    int filter=-1;
    int bone=15,scroll=0,page=0,rate=2,clip=0;
    static constexpr int rows=19,fps=30;
    static constexpr float speeds[]={.25f,.5f,1.f,1.5f,2.f};
    float time=0;
    std::array<bool,bones> folded{};
    std::array<int,bones> order{},depth{};
    int count=0;
    void visit(int id,int level){
        order[count++]=id;depth[id]=level;
        if(!folded[id])for(int j=0;j<(draft?draft->rig.count:base);++j)
            if((draft?draft->rig.parent[j]:blank::bones[j].parent)==id&&(!draft||!draft->rig.deleted[j]))visit(j,level+1);
    }
    void tree(){
        count=0;visit(0,0);
        if(draft)for(int b=1;b<draft->rig.count;++b)if(draft->rig.parent[b]<0&&!draft->rig.deleted[b])visit(b,0);
        scroll=std::clamp(scroll,0,std::max(0,count-rows));
    }
    void choose(int index,int total){
        clip=std::clamp(index,0,std::max(0,total-1));page=clip/14;
        time=0;playing=scrubbing=false;edit.clear();edit.release();edit.zoom=1;edit.offset=0;
    }
    void seek(float t,float duration){
        playing=false;time=std::clamp(t,0.f,duration);
    }
    void toggle(float duration){
        if(duration<=0)return;
        if(time>=duration)time=0;
        playing=!playing;
    }
    void tick(float dt,float duration){
        if(!playing||duration<=0)return;
        time+=dt*speeds[rate];
        if(time>=duration){
            if(loop)time=std::fmod(time,duration);
            else seek(duration,duration);
        }
    }
    // The motion sampler wraps at duration. Keep the last pose visible.
    float sampleTime(float duration)const{return std::min(time,std::nextafter(duration,0.f));}
    float cursor(float px,const dock::Box& r)const{
        return std::clamp(((px-r.x)*756.f/r.w-112.f)/624.f,0.f,1.f);
    }
};
inline Studio state;
}
