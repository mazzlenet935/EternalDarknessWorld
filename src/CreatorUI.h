#pragma once
#include "Identity.h"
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
struct Snapshot {
    appearance::Appearance look;
    identity::Selection identity;
};
inline bool same(const Snapshot& a,const Snapshot& b){
    auto& x=a.look;auto& y=b.look;
    return x.body==y.body&&x.hair==y.hair&&x.cloth==y.cloth&&x.skin==y.skin&&x.hairColor==y.hairColor&&x.clothColor==y.clothColor&&x.eyeColor==y.eyeColor&&x.eyes==y.eyes&&x.morph==y.morph&&a.identity==b.identity;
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
