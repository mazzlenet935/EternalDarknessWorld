#pragma once
#include "Identity.h"
#include <map>
#include <iomanip>
namespace edw::creator {
inline constexpr float railRight=-.68f, panelLeft=.24f, headerBottom=.82f, footerTop=-.78f;
inline constexpr float sliderX=.30f, sliderW=.61f;
inline constexpr size_t pageSize=12;
enum Category : size_t {Body,Shape,Face,Marks,Hair,Clothes,Accessories,Equipment,Voice,CategoryCount};
inline constexpr const char* labels[]={"CUERPO","PROPORCIONES","ROSTRO","MARCAS","CABELLO","VESTIMENTA","ACCESORIOS","EQUIPO","VOZ Y ANIM."};
struct Browser {
    size_t category=Body, sub=0,page=0;
    void open(size_t c){category=std::min(c,size_t(CategoryCount-1));sub=0;page=0;}
    void choose(size_t s,size_t selected=0){sub=s;page=selected/pageSize;}
    static size_t pages(size_t count){return count?(count-1)/pageSize+1:1;}
    void clamp(size_t count){page=std::min(page,pages(count)-1);}
    void move(int direction,size_t count){clamp(count);if(direction<0&&page>0)--page;else if(direction>0&&page+1<pages(count))++page;}
};
struct Layer {
    bool face=false;
    size_t slot=0,choice=0,tint=0;
    float x=0,y=0,z=0,scale=1,angle=0;
    bool operator==(const Layer&)const=default;
};
struct Extras {
    std::string race;
    int skin=-1;
    std::vector<Layer> layers;
    bool operator==(const Extras&)const=default;
};
inline constexpr Vec fantasy[]={{.77f,.08f,.09f},{.24f,.51f,.17f},{.43f,.47f,.5f},{.17f,.39f,.74f},{.48f,.19f,.63f},{.1f,.11f,.16f},{.12f,.72f,.65f},{.8f,.48f,.12f}};
struct Snapshot {
    appearance::Appearance look;
    identity::Selection identity;
    Extras extra;
};
inline bool same(const Snapshot& a,const Snapshot& b){
    auto& x=a.look;auto& y=b.look;
    return x.body==y.body&&x.hair==y.hair&&x.cloth==y.cloth&&x.skin==y.skin&&x.hairColor==y.hairColor&&x.clothColor==y.clothColor&&x.eyeColor==y.eyeColor&&x.eyes==y.eyes&&x.morph==y.morph&&a.identity==b.identity&&a.extra==b.extra;
}
inline bool writeModel(std::ostream& out,const Snapshot& m){
    auto& e=m.extra;
    if(e.race.size()>256||e.layers.size()>256)return false;
    out<<"EDW_MODEL_1 "<<std::quoted(e.race)<<' '<<e.skin<<' '<<e.layers.size()<<'\n';
    if(!appearance::write(out,m.look))return false;
    identity::write(out,m.identity);
    out<<std::setprecision(9);
    for(auto& l:e.layers)out<<l.face<<' '<<l.slot<<' '<<l.choice<<' '<<l.tint<<' '<<l.x<<' '<<l.y<<' '<<l.z<<' '<<l.scale<<' '<<l.angle<<'\n';
    return bool(out);
}
inline bool readModel(std::istream& in,Snapshot& model,const identity::Catalog& bank){
    Snapshot m;std::string tag;size_t n;auto& e=m.extra;
    if(!(in>>tag>>std::quoted(e.race)>>e.skin>>n)||tag!="EDW_MODEL_1"||n>256||e.race.size()>256||e.skin< -1||e.skin>=8)return false;
    if(!appearance::read(in,m.look)||!identity::read(in,m.identity,bank))return false;
    for(size_t i=0;i<n;++i){
        Layer l;
        if(!(in>>l.face>>l.slot>>l.choice>>l.tint>>l.x>>l.y>>l.z>>l.scale>>l.angle)||!l.choice||l.tint>8)return false;
        if(l.face?(l.slot>=identity::faceSlots||l.choice>bank.faces[l.slot].size()):(l.slot>=identity::partSlots||l.choice>bank.parts[l.slot].size()))return false;
        for(float v:{l.x,l.y,l.z,l.scale,l.angle})if(!std::isfinite(v)||std::abs(v)>360)return false;
        if(l.scale<.05f||l.scale>5||std::max({std::abs(l.x),std::abs(l.y),std::abs(l.z)})>4)return false;
        e.layers.push_back(l);
    }
    model=std::move(m);return true;
}
struct History{
    std::vector<Snapshot> past,future;
    void clear(){past.clear();future.clear();}
    static void push(std::vector<Snapshot>& v,const Snapshot& s){if(v.size()>=40)v.erase(v.begin());v.push_back(s);}
    void record(const Snapshot& s){push(past,s);future.clear();}
    bool undo(Snapshot& s){while(!past.empty()){auto p=past.back();past.pop_back();if(same(s,p))continue;push(future,s);s=p;return true;}return false;}
    bool redo(Snapshot& s){while(!future.empty()){auto p=future.back();future.pop_back();if(same(s,p))continue;push(past,s);s=p;return true;}return false;}
};
inline float slider(float x,float lo,float hi){return lo+(hi-lo)*std::clamp((x-sliderX)/sliderW,0.f,1.f);}
inline size_t faceSlot(const Browser& b){return b.category==Marks?3+b.sub+1:b.sub;}
inline size_t partSlot(const Browser& b){return b.category==Hair?4:b.category==Clothes?b.sub-1:b.category==Equipment?11+b.sub:5+b.sub;}
}
