#pragma once
#include "AnimationStudio.h"

namespace edw::eal {
inline bool active=false;
inline bool studio(){return active||eas::state.active;}
inline constexpr const char* titles[]={"VISTA 3D","BIBLIOTECA","","JERARQUIA","OPCIONES"};
inline dock::Layout defaults(){
    auto l=eas::defaults();
    l.panels[dock::Parts]={8,519,1350,219};
    l.panels[dock::Library].h=l.panels[dock::Inspector].h=466;
    return l;
}
inline dock::Box canvas(int id){
    if(id==dock::Viewport)return dock::source[id];
    auto r=defaults().panels[id];
    return {0,-25,r.w,r.h-1};
}
// Use the base rig independently of any animation draft open in EAS.
struct Tree {
    static constexpr int rows=12;
    int count=0,scroll=0,selected=-1;
    std::array<bool,blank::boneCount> folded{};
    std::array<int,blank::boneCount> order{},depth{};
    void visit(int b,int level){
        order[count++]=b;depth[b]=level;
        if(!folded[b])for(int i=1;i<int(blank::boneCount);++i)
            if(blank::bones[i].parent==b)visit(i,level+1);
    }
    void update(){
        count=0;visit(0,0);
        scroll=std::clamp(scroll,0,std::max(0,count-rows));
    }
};
inline Tree tree;
}
